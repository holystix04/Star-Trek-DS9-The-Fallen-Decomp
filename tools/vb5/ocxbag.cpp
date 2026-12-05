// ocxbag: turn a hosted control's persisted state (the OleObjectBlob a
// compiled VB form keeps) into the property-bag text VB writes in a .frm.
//
//     ocxbag <clsid> <blob file> <frx file>
//     ocxbag -b <list>        (many: clsid, blob, frx per line, tab separated)
//
// The control does the conversion itself: it is created, loads the blob
// through IPersistStreamInit (or IPersistStream), and saves its properties
// into a property bag that prints each one. Objects a property holds (a
// font, a picture) are written the way VB writes them: an object that can
// save to a property bag becomes a nested block; any other is saved as a
// stream and appended to the .frx file, and the line names its offset.
//
// Output, one line per property:
//     P <depth> <name> <vartype> <value>
//     B <depth> <name> <clsid>          (a nested object begins)
//     E <depth>                         (it ends)
//     X <depth> <name> <frx offset> <length>
//     !  <message>                      (an error)
// Strings are printed with C escapes for bytes below 0x20 and backslash.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <olectl.h>
#include <stdio.h>
#include <tlhelp32.h>

static FILE *g_frx;
static int g_depth;
static BOOL g_all = FALSE;	// -a: save every property, defaults too

static void print_escaped(const char *s)
{
	for (; *s; s++) {
		unsigned char c = (unsigned char)*s;
		if (c == '\\') fputs("\\\\", stdout);
		else if (c < 0x20) printf("\\x%02x", c);
		else putchar(c);
	}
}

static void guid_str(REFGUID g, char *out)
{
	sprintf(out, "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
		g.Data1, g.Data2, g.Data3, g.Data4[0], g.Data4[1], g.Data4[2],
		g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
}

static void save_object(const char *name, IUnknown *unk);

// The container. Some controls (SSTab) use their client site while loading
// and fault without one, and it supplies the ambient properties: UserMode is
// False, as in VB's designer, so a control keeps pictures in the format it
// loaded them in (OleLoadPicture's fRunmode) instead of re-encoding them.
class Site : public IOleClientSite, public IDispatch {
public:
	STDMETHODIMP QueryInterface(REFIID iid, void **out)
	{
		if (getenv("OCXBAG_TRACE")) { char g[64]; guid_str(iid, g); fprintf(stderr, "site QI %s\n", g); }
		if (iid == IID_IUnknown || iid == IID_IOleClientSite) { *out = (IOleClientSite *)this; return S_OK; }
		if (iid == IID_IDispatch) { *out = (IDispatch *)this; return S_OK; }
		*out = NULL;
		return E_NOINTERFACE;
	}
	STDMETHODIMP_(ULONG) AddRef() { return 1; }
	STDMETHODIMP_(ULONG) Release() { return 1; }
	STDMETHODIMP SaveObject() { return E_NOTIMPL; }
	STDMETHODIMP GetMoniker(DWORD, DWORD, IMoniker **m) { *m = NULL; return E_NOTIMPL; }
	STDMETHODIMP GetContainer(IOleContainer **c) { *c = NULL; return E_NOINTERFACE; }
	STDMETHODIMP ShowObject() { return S_OK; }
	STDMETHODIMP OnShowWindow(BOOL) { return S_OK; }
	STDMETHODIMP RequestNewObjectLayout() { return E_NOTIMPL; }
	STDMETHODIMP GetTypeInfoCount(UINT *n) { *n = 0; return S_OK; }
	STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo **t) { *t = NULL; return E_NOTIMPL; }
	STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR *, UINT, LCID, DISPID *) { return E_NOTIMPL; }
	STDMETHODIMP Invoke(DISPID id, REFIID, LCID, WORD, DISPPARAMS *, VARIANT *result, EXCEPINFO *, UINT *)
	{
		if (getenv("OCXBAG_TRACE")) fprintf(stderr, "ambient %ld\n", id);
		if (id == DISPID_AMBIENT_USERMODE && result) {
			VariantInit(result);
			V_VT(result) = VT_BOOL;
			V_BOOL(result) = VARIANT_FALSE;
			return S_OK;
		}
		return DISP_E_MEMBERNOTFOUND;
	}
};
static Site g_site;

// In VB's designer a control gets its pictures as objects VB loaded with
// OleLoadPicture(fRunmode = FALSE), which keeps the bytes it was given; a
// control loading its own blob passes TRUE and the picture comes back
// re-encoded. The controls' imports of OleLoadPicture are pointed here.
typedef HRESULT (STDAPICALLTYPE *LoadPictureFn)(LPSTREAM, LONG, BOOL, REFIID, LPVOID *);
static LoadPictureFn g_load_picture;

static HRESULT STDAPICALLTYPE design_load_picture(LPSTREAM st, LONG size, BOOL, REFIID iid, LPVOID *out)
{
	return g_load_picture(st, size, FALSE, iid, out);
}

static void redirect_imports(void)
{
	HMODULE oa = GetModuleHandleA("oleaut32.dll");
	g_load_picture = (LoadPictureFn)GetProcAddress(oa, "OleLoadPicture");
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
	MODULEENTRY32 me;
	me.dwSize = sizeof me;
	for (BOOL ok = Module32First(snap, &me); ok; ok = Module32Next(snap, &me)) {
		BYTE *base = me.modBaseAddr;
		IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
		IMAGE_DATA_DIRECTORY *dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
		if (!dir->VirtualAddress || me.hModule == oa) continue;
		for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + dir->VirtualAddress); d->Name; d++) {
			for (DWORD *slot = (DWORD *)(base + d->FirstThunk); *slot; slot++) {
				if (*slot != (DWORD)g_load_picture) continue;
				DWORD old;
				VirtualProtect(slot, 4, PAGE_READWRITE, &old);
				*slot = (DWORD)design_load_picture;
				VirtualProtect(slot, 4, old, &old);
			}
		}
	}
	CloseHandle(snap);
}

class Bag : public IPropertyBag {
public:
	ULONG refs;
	Bag() : refs(1) {}
	STDMETHODIMP QueryInterface(REFIID iid, void **out)
	{
		if (iid == IID_IUnknown || iid == IID_IPropertyBag) { *out = this; AddRef(); return S_OK; }
		*out = NULL;
		return E_NOINTERFACE;
	}
	STDMETHODIMP_(ULONG) AddRef() { return ++refs; }
	STDMETHODIMP_(ULONG) Release() { return --refs; }
	STDMETHODIMP Read(LPCOLESTR, VARIANT *, IErrorLog *) { return E_INVALIDARG; }
	STDMETHODIMP Write(LPCOLESTR wname, VARIANT *v)
	{
		char name[256];
		WideCharToMultiByte(CP_ACP, 0, wname, -1, name, sizeof name, NULL, NULL);
		if (V_VT(v) == VT_UNKNOWN || V_VT(v) == VT_DISPATCH) {
			save_object(name, V_UNKNOWN(v));
			return S_OK;
		}
		VARIANT s;
		VariantInit(&s);
		char buf[8192] = "";
		if (V_VT(v) == VT_BSTR) {
			WideCharToMultiByte(CP_ACP, 0, V_BSTR(v), SysStringLen(V_BSTR(v)) + 1, buf, sizeof buf, NULL, NULL);
		} else if (SUCCEEDED(VariantChangeTypeEx(&s, v, 0x409, 0, VT_BSTR))) {
			WideCharToMultiByte(CP_ACP, 0, V_BSTR(&s), -1, buf, sizeof buf, NULL, NULL);
			VariantClear(&s);
		} else {
			strcpy(buf, "?");
		}
		printf("P\t%d\t%s\t%d\t", g_depth, name, V_VT(v));
		print_escaped(buf);
		printf("\n");
		return S_OK;
	}
};

static void save_object(const char *name, IUnknown *unk)
{
	IPersistPropertyBag *ppb = NULL;
	IPersistStream *ps = NULL;
	CLSID clsid = CLSID_NULL;
	char g[64];
	if (!unk) { printf("P\t%d\t%s\t13\tNothing\n", g_depth, name); return; }
	if (SUCCEEDED(unk->QueryInterface(IID_IPersistPropertyBag, (void **)&ppb))) {
		Bag bag;
		ppb->GetClassID(&clsid);
		guid_str(clsid, g);
		printf("B\t%d\t%s\t%s\n", g_depth, name, g);
		g_depth++;
		HRESULT hr = ppb->Save(&bag, TRUE, FALSE);
		g_depth--;
		if (FAILED(hr)) printf("!\tnested save of %s failed %08lx\n", name, hr);
		printf("E\t%d\n", g_depth);
		ppb->Release();
		return;
	}
	if (SUCCEEDED(unk->QueryInterface(IID_IPersistStream, (void **)&ps))) {
		// VB's .frx entry for an object: its length, then the object as
		// OleSaveToStream writes it (the CLSID, then the object's stream).
		IStream *st;
		CreateStreamOnHGlobal(NULL, TRUE, &st);
		long at = ftell(g_frx);
		HRESULT hr = OleSaveToStream(ps, st);
		if (FAILED(hr)) printf("!\tstream save of %s failed %08lx\n", name, hr);
		STATSTG stat;
		st->Stat(&stat, STATFLAG_NONAME);
		LARGE_INTEGER zero = {0};
		st->Seek(zero, STREAM_SEEK_SET, NULL);
		DWORD n = stat.cbSize.LowPart, got;
		char *buf = (char *)malloc(n ? n : 1);
		st->Read(buf, n, &got);
		fwrite(&got, 4, 1, g_frx);
		fwrite(buf, 1, got, g_frx);
		free(buf);
		printf("X\t%d\t%s\t%ld\t%lu\n", g_depth, name, at, got + 4);
		st->Release();
		ps->Release();
		return;
	}
	printf("!\t%s holds an object that cannot be saved\n", name);
}

// Convert one blob; the text goes to stdout, objects to the .frx file.
static int convert(const char *clsid_str, const char *blob_path, const char *frx_path)
{
	WCHAR wclsid[64];
	CLSID clsid;
	MultiByteToWideChar(CP_ACP, 0, clsid_str, -1, wclsid, 64);
	if (FAILED(CLSIDFromString(wclsid, &clsid))) { printf("!\tbad clsid\n"); return 1; }

	FILE *f = fopen(blob_path, "rb");
	if (!f) { printf("!\tcannot open blob\n"); return 1; }
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n ? n : 1);
	fread(GlobalLock(h), 1, n, f);
	GlobalUnlock(h);
	fclose(f);
	g_frx = fopen(frx_path, "wb");

	IUnknown *unk = NULL;
	HRESULT hr = CoCreateInstance(clsid, NULL, CLSCTX_INPROC_SERVER, IID_IUnknown, (void **)&unk);
	if (FAILED(hr)) { printf("!\tCoCreateInstance %08lx\n", hr); fclose(g_frx); return 1; }
	redirect_imports();
	IOleObject *ole = NULL;
	if (SUCCEEDED(unk->QueryInterface(IID_IOleObject, (void **)&ole))) {
		ole->SetClientSite(&g_site);
		ole->Release();
	}
	IStream *st;
	CreateStreamOnHGlobal(h, TRUE, &st);
	IPersistStreamInit *psi = NULL;
	IPersistStream *ps = NULL;
	if (SUCCEEDED(unk->QueryInterface(IID_IPersistStreamInit, (void **)&psi))) {
		hr = psi->Load(st);
		psi->Release();
	} else if (SUCCEEDED(unk->QueryInterface(IID_IPersistStream, (void **)&ps))) {
		hr = ps->Load(st);
		ps->Release();
	} else {
		printf("!\tno IPersistStream(Init)\n");
		fclose(g_frx);
		return 1;
	}
	st->Release();
	if (FAILED(hr)) { printf("!\tLoad %08lx\n", hr); fclose(g_frx); return 1; }
	IPersistPropertyBag *ppb = NULL;
	if (FAILED(unk->QueryInterface(IID_IPersistPropertyBag, (void **)&ppb))) {
		printf("!\tno IPersistPropertyBag\n");
		fclose(g_frx);
		return 1;
	}
	Bag bag;
	hr = ppb->Save(&bag, TRUE, g_all);
	if (FAILED(hr)) printf("!\tSave %08lx\n", hr);
	ppb->Release();
	if (SUCCEEDED(unk->QueryInterface(IID_IOleObject, (void **)&ole))) {
		ole->SetClientSite(NULL);
		ole->Close(OLECLOSE_NOSAVE);
		ole->Release();
	}
	unk->Release();
	fclose(g_frx);
	return 0;
}

// ocxbag <clsid> <blob> <frx>, or ocxbag -b <list>: one conversion per line
// of the list (clsid, blob and frx paths, tab separated), each output
// preceded by a line "= <line number>".
int main(int argc, char **argv)
{
	OleInitialize(NULL);
	if (argc > 1 && !strcmp(argv[1], "-a")) { g_all = TRUE; argc--; argv++; }
	if (argc == 3 && !strcmp(argv[1], "-b")) {
		FILE *l = fopen(argv[2], "r");
		char line[2048];
		int k = 0;
		if (!l) { printf("!\tcannot open list\n"); return 1; }
		while (fgets(line, sizeof line, l)) {
			char *a = strtok(line, "\t\r\n"), *b = strtok(NULL, "\t\r\n"), *c = strtok(NULL, "\t\r\n");
			printf("=\t%d\n", k++);
			if (a && b && c) convert(a, b, c);
			fflush(stdout);
		}
		fclose(l);
		return 0;
	}
	if (argc < 4) { fprintf(stderr, "usage: ocxbag <clsid> <blob> <frx> | ocxbag -b <list>\n"); return 2; }
	int r = convert(argv[1], argv[2], argv[3]);
	fflush(stdout);
	return r;
}
