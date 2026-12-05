"""The qsort of the Windows C runtime the original toolchain ran on.

link.exe sorts the import address table by DLL with qsort, which is not
stable: imports from the same DLL come out in a fixed but shuffled order.
To rebuild an image, the build needs that exact shuffle, so this is the
classic algorithm (msvcrt.dll up to VC6): the middle element is swapped to
the front as the pivot, and runs of up to 8 elements are finished with a
selection sort that moves the largest element to the end.

Comparisons only look at keys, so the shuffle depends only on the sequence
of keys; permutation() returns it.
"""

from __future__ import annotations

from typing import Callable, Sequence, TypeVar

T = TypeVar("T")
CUTOFF = 8


def _selection(a: list, lo: int, hi: int, cmp: Callable) -> None:
    while hi > lo:
        top = lo
        for p in range(lo + 1, hi + 1):
            if cmp(a[p], a[top]) > 0:
                top = p
        a[top], a[hi] = a[hi], a[top]
        hi -= 1


def qsort(a: list[T], cmp: Callable[[T, T], int]) -> None:
    """Sort a in place exactly as the old CRT qsort does."""
    if len(a) < 2:
        return
    pending: list[tuple[int, int]] = []
    lo, hi = 0, len(a) - 1
    while True:
        size = hi - lo + 1
        if size <= CUTOFF:
            _selection(a, lo, hi, cmp)
        else:
            mid = lo + size // 2
            a[mid], a[lo] = a[lo], a[mid]
            left, right = lo, hi + 1
            while True:
                left += 1
                while left <= hi and cmp(a[left], a[lo]) <= 0:
                    left += 1
                right -= 1
                while right > lo and cmp(a[right], a[lo]) >= 0:
                    right -= 1
                if right < left:
                    break
                a[left], a[right] = a[right], a[left]
            a[lo], a[right] = a[right], a[lo]
            # Carry on with the smaller part; keep the larger one for later.
            if right - 1 - lo >= hi - left:
                if lo + 1 < right:
                    pending.append((lo, right - 1))
                if left < hi:
                    lo = left
                    continue
            else:
                if left < hi:
                    pending.append((left, hi))
                if lo + 1 < right:
                    hi = right - 1
                    continue
        if not pending:
            return
        lo, hi = pending.pop()


def permutation(keys: Sequence) -> list[int]:
    """p such that sorting keys gives [keys[p[0]], keys[p[1]], ...]."""
    tagged = [(k, i) for i, k in enumerate(keys)]
    qsort(tagged, lambda x, y: (x[0] > y[0]) - (x[0] < y[0]))
    return [i for _, i in tagged]
