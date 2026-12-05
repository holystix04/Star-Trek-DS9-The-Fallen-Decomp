/*
 * tlbdump: list every type in a type library, one line per member, so the
 * VB5 tools can name what p-code calls through a vtable or a DISPID.
 *
 *     tlbdump <file-with-typelib> [<file> ...]
 *
 * Built with the VC6 toolchain and run under Wine (tools/vb5/typelibs.py
 * does both). Output, tab separated:
 *
 *   L  <file> <libname> <guid>
 *   T  <index> <kind> <name> <guid> <flags> <cFuncs> <cVars> <cbSizeVft> <cImplTypes> <alias>
 *   I  <impl index> <flags> <referenced type name> <referenced guid>
 *   F  <memid> <invkind> <oVft> <funckind> <callconv> <cParams> <cParamsOpt> <flags> <ret> <name> <params...>
 *   V  <memid> <varkind> <oInst> <flags> <type> <name> [<constant value>]
 *
 * A parameter is printed as `<name>:<type>:<PARAMFLAGS>`.
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <stdio.h>

static void guid_str(const GUID *g, char *out)
{
	sprintf(out, "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
		g->Data1, g->Data2, g->Data3, g->Data4[0], g->Data4[1], g->Data4[2],
		g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
}

static void wprint(BSTR s)
{
	char buf[1024];
	if (!s) { fputs("-", stdout); return; }
	WideCharToMultiByte(CP_ACP, 0, s, -1, buf, sizeof buf, NULL, NULL);
	fputs(buf, stdout);
}

static void type_str(ITypeInfo *ti, TYPEDESC *td, char *out, int len);

static void ref_name(ITypeInfo *ti, HREFTYPE h, char *out, int len)
{
	ITypeInfo *rt;
	BSTR name = NULL;
	if (FAILED(ti->lpVtbl->GetRefTypeInfo(ti, h, &rt))) { strcpy(out, "?ref"); return; }
	rt->lpVtbl->GetDocumentation(rt, MEMBERID_NIL, &name, NULL, NULL, NULL);
	if (name) WideCharToMultiByte(CP_ACP, 0, name, -1, out, len, NULL, NULL);
	else strcpy(out, "?");
	SysFreeString(name);
	rt->lpVtbl->Release(rt);
}

static void type_str(ITypeInfo *ti, TYPEDESC *td, char *out, int len)
{
	char inner[256];
	switch (td->vt) {
	case VT_PTR:
		type_str(ti, td->lptdesc, inner, sizeof inner);
		_snprintf(out, len, "%s*", inner);
		break;
	case VT_SAFEARRAY:
		type_str(ti, td->lptdesc, inner, sizeof inner);
		_snprintf(out, len, "%s()", inner);
		break;
	case VT_CARRAY:
		type_str(ti, &td->lpadesc->tdescElem, inner, sizeof inner);
		_snprintf(out, len, "%s[%lu]", inner, td->lpadesc->rgbounds[0].cElements);
		break;
	case VT_USERDEFINED:
		ref_name(ti, td->hreftype, inner, sizeof inner);
		_snprintf(out, len, "@%s", inner);
		break;
	default:
		_snprintf(out, len, "%d", td->vt);
	}
}

static void dump_value(VARIANT *v)
{
	VARIANT s;
	VariantInit(&s);
	if (SUCCEEDED(VariantChangeType(&s, v, 0, VT_BSTR))) {
		printf("\t%d:", v->vt);
		wprint(s.bstrVal);
		VariantClear(&s);
	}
}

static void dump_lib(const char *file)
{
	WCHAR wfile[MAX_PATH];
	ITypeLib *tl;
	TLIBATTR *la;
	BSTR name = NULL;
	char g[64];
	UINT i, n;
	HRESULT hr;

	MultiByteToWideChar(CP_ACP, 0, file, -1, wfile, MAX_PATH);
	hr = LoadTypeLibEx(wfile, REGKIND_NONE, &tl);
	if (FAILED(hr)) { printf("E\t%s\t%08lx\n", file, hr); return; }
	tl->lpVtbl->GetLibAttr(tl, &la);
	tl->lpVtbl->GetDocumentation(tl, -1, &name, NULL, NULL, NULL);
	guid_str(&la->guid, g);
	printf("L\t%s\t", file); wprint(name); printf("\t%s\t%d.%d\n", g, la->wMajorVerNum, la->wMinorVerNum);
	SysFreeString(name);
	tl->lpVtbl->ReleaseTLibAttr(tl, la);

	n = tl->lpVtbl->GetTypeInfoCount(tl);
	for (i = 0; i < n; i++) {
		ITypeInfo *ti;
		TYPEATTR *ta;
		UINT k;
		char alias[256] = "-";
		if (FAILED(tl->lpVtbl->GetTypeInfo(tl, i, &ti))) continue;
		ti->lpVtbl->GetTypeAttr(ti, &ta);
		name = NULL;
		ti->lpVtbl->GetDocumentation(ti, MEMBERID_NIL, &name, NULL, NULL, NULL);
		guid_str(&ta->guid, g);
		if (ta->typekind == TKIND_ALIAS) type_str(ti, &ta->tdescAlias, alias, sizeof alias);
		printf("T\t%u\t%d\t", i, ta->typekind); wprint(name);
		printf("\t%s\t%x\t%u\t%u\t%u\t%u\t%s\n", g, ta->wTypeFlags, ta->cFuncs, ta->cVars,
		       ta->cbSizeVft, ta->cImplTypes, alias);
		SysFreeString(name);

		for (k = 0; k < ta->cImplTypes; k++) {
			HREFTYPE h;
			INT fl = 0;
			ITypeInfo *rt;
			char rn[256];
			ti->lpVtbl->GetImplTypeFlags(ti, k, &fl);
			if (FAILED(ti->lpVtbl->GetRefTypeOfImplType(ti, k, &h))) continue;
			ref_name(ti, h, rn, sizeof rn);
			strcpy(g, "-");
			if (SUCCEEDED(ti->lpVtbl->GetRefTypeInfo(ti, h, &rt))) {
				TYPEATTR *ra;
				rt->lpVtbl->GetTypeAttr(rt, &ra);
				guid_str(&ra->guid, g);
				rt->lpVtbl->ReleaseTypeAttr(rt, ra);
				rt->lpVtbl->Release(rt);
			}
			printf("I\t%u\t%x\t%s\t%s\n", k, fl, rn, g);
		}

		for (k = 0; k < ta->cFuncs; k++) {
			FUNCDESC *fd;
			BSTR names[64];
			UINT got = 0, p;
			char t[256];
			if (FAILED(ti->lpVtbl->GetFuncDesc(ti, k, &fd))) continue;
			ti->lpVtbl->GetNames(ti, fd->memid, names, 64, &got);
			type_str(ti, &fd->elemdescFunc.tdesc, t, sizeof t);
			printf("F\t%ld\t%d\t%d\t%d\t%d\t%d\t%d\t%x\t%s\t", fd->memid, fd->invkind, fd->oVft,
			       fd->funckind, fd->callconv, fd->cParams, fd->cParamsOpt, fd->wFuncFlags, t);
			wprint(got ? names[0] : NULL);
			for (p = 0; p < (UINT)fd->cParams; p++) {
				type_str(ti, &fd->lprgelemdescParam[p].tdesc, t, sizeof t);
				printf("\t");
				wprint(p + 1 < got ? names[p + 1] : NULL);
				printf(":%s:%x", t, fd->lprgelemdescParam[p].paramdesc.wParamFlags);
			}
			printf("\n");
			for (p = 0; p < got; p++) SysFreeString(names[p]);
			ti->lpVtbl->ReleaseFuncDesc(ti, fd);
		}
		for (k = 0; k < ta->cVars; k++) {
			VARDESC *vd;
			char t[256];
			if (FAILED(ti->lpVtbl->GetVarDesc(ti, k, &vd))) continue;
			name = NULL;
			ti->lpVtbl->GetDocumentation(ti, vd->memid, &name, NULL, NULL, NULL);
			type_str(ti, &vd->elemdescVar.tdesc, t, sizeof t);
			printf("V\t%ld\t%d\t%ld\t%x\t%s\t", vd->memid, vd->varkind,
			       vd->varkind == VAR_CONST ? 0 : vd->oInst, vd->wVarFlags, t);
			wprint(name);
			if (vd->varkind == VAR_CONST) dump_value(vd->lpvarValue);
			printf("\n");
			SysFreeString(name);
			ti->lpVtbl->ReleaseVarDesc(ti, vd);
		}
		ti->lpVtbl->ReleaseTypeAttr(ti, ta);
		ti->lpVtbl->Release(ti);
	}
	tl->lpVtbl->Release(tl);
}

int main(int argc, char **argv)
{
	int i;
	OleInitialize(NULL);
	for (i = 1; i < argc; i++) dump_lib(argv[i]);
	fflush(stdout);
	return 0;
}
