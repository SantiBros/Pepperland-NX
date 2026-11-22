#!/usr/bin/env python3
"""Changes made to the recompiler's output after `rexglue codegen`.

Run it on the generated directory once codegen has written it; running it again changes nothing.

1. tbrb_pch.h, DEFINE_REX_FUNC: GCC drops attributes written before `extern "C"`, so the weak alias
   that lets src/ override a game function was lost. A GCC branch puts them after the declarator
   (the SDK's Switch patch series makes the same change in its own pch template).
2. Every Xenon `db16cyc` (busy-wait hint, for which the recompiler emits nothing) gets a call to
   REX_SPIN_HINT(), tbrb_spin_hint() from src/tbrb_spin.cpp. The macro is defined at the top of the
   few sources that use it, not in tbrb_pch.h, so that adding it does not rebuild every source.
3. PowerPC memory barriers. The codegen was written for x86, which orders memory by itself, so
   sync, lwsync, eieio and isync are left as comments; the Switch's Cortex-A57 reorders loads and
   stores, so a lock released with `lwsync; stw` (the game's job barrier, sub_8267CC10) could be
   seen released before the data it protects. Each gets the matching ARM fence, as the Max Payne 3
   Switch port does (its tools/patch_barriers.py): sync and eieio a full fence, lwsync
   acquire-release, isync acquire. Defined at the top of the sources that use them, like 2.

Usage: python3 -I tools/patch_generated.py generated/default
"""
import pathlib
import re
import sys

GCC_BRANCH = '''#elif defined(__GNUC__) && !defined(__clang__)
// GCC drops attributes placed ahead of extern "C"; after the declarator it emits both symbols
// (the SDK's Switch series makes the same change in its pch template).
#define DEFINE_REX_FUNC(name)                                       \\
  extern "C" REX_FUNC(name)                                         \\
      __attribute__((alias("__imp__" #name), weak, noinline));      \\
  REX_EXTERN(__imp__##name)
'''

SPIN_DEFINE = '''// Xenon db16cyc (busy-wait hint): src/tbrb_spin.cpp, inserted by tools/patch_generated.py
#ifndef REX_SPIN_HINT
extern "C" void tbrb_spin_hint(void);
#define REX_SPIN_HINT() tbrb_spin_hint()
#endif
'''


def patch_pch(path: pathlib.Path) -> bool:
    text = path.read_text()
    changed = False
    if 'defined(__GNUC__) && !defined(__clang__)\n// GCC drops' not in text:
        # Insert the GCC branch before the generic #else of the DEFINE_REX_FUNC block.
        start = text.index('#ifndef DEFINE_REX_FUNC')
        generic = text.index('#else\n#define DEFINE_REX_FUNC(name)', start)
        text = text[:generic] + GCC_BRANCH + text[generic:]
        changed = True
    if changed:
        path.write_text(text)
    return changed


HINT_LINE = re.compile(r'^(\s*)// db16cyc\s*$')
FENCE_LINE = re.compile(r'^(\s*)// (sync|lwsync|eieio|isync)\s*$')
FENCES = {'sync': 'REX_PPC_SYNC', 'lwsync': 'REX_PPC_LWSYNC', 'eieio': 'REX_PPC_EIEIO',
          'isync': 'REX_PPC_ISYNC'}
FENCE_DEFINE = '''// PowerPC barriers as ARM fences, inserted by tools/patch_generated.py
#ifndef REX_PPC_SYNC
#define REX_PPC_SYNC() __atomic_thread_fence(__ATOMIC_SEQ_CST)
#define REX_PPC_LWSYNC() __atomic_thread_fence(__ATOMIC_ACQ_REL)
#define REX_PPC_EIEIO() __atomic_thread_fence(__ATOMIC_SEQ_CST)
#define REX_PPC_ISYNC() __atomic_thread_fence(__ATOMIC_ACQUIRE)
#endif
'''


def insert_define(out, define):
    # After the last #include at the top of the file.
    last_include = max(i for i, l in enumerate(out[:200]) if l.startswith('#include'))
    out[last_include + 1:last_include + 1] = define.rstrip('\n').split('\n')


def patch_sources(directory: pathlib.Path):
    hints = fences = 0
    for source in sorted(directory.glob('*.cpp')):
        lines = source.read_text().split('\n')
        out = []
        changed = False
        for i, line in enumerate(lines):
            out.append(line)
            following = lines[i + 1] if i + 1 < len(lines) else ''
            match = HINT_LINE.match(line)
            if match and 'REX_SPIN_HINT()' not in following:
                out.append(match.group(1) + 'REX_SPIN_HINT();')
                hints += 1
                changed = True
            match = FENCE_LINE.match(line)
            if match and 'REX_PPC_' not in following:
                out.append(match.group(1) + FENCES[match.group(2)] + '();')
                fences += 1
                changed = True
        uses_hint = any('REX_SPIN_HINT();' in l for l in out)
        uses_fence = any(l.strip().startswith('REX_PPC_') for l in out)
        if uses_hint and not any(l.startswith('#define REX_SPIN_HINT') for l in out):
            insert_define(out, SPIN_DEFINE)
            changed = True
        if uses_fence and not any(l.startswith('#define REX_PPC_SYNC') for l in out):
            insert_define(out, FENCE_DEFINE)
            changed = True
        if changed:
            source.write_text('\n'.join(out))
    return hints, fences


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    directory = pathlib.Path(sys.argv[1])
    pch = directory / 'tbrb_pch.h'
    print('tbrb_pch.h:', 'patched' if patch_pch(pch) else 'already patched')
    hints, fences = patch_sources(directory)
    print(f'inserted: {hints} spin hints, {fences} fences')


if __name__ == '__main__':
    main()
