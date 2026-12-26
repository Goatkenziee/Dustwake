#!/usr/bin/env python3
"""Bench: local names that hide a name outside the function. Unreal's build on Windows takes that as an error (C4456 to C4459).
clang and gcc only look at the class and at the innermost namespace. This one looks at all of them: the file, every namespace around, and what "using namespace" brings.
  python3 Bench/hides.py            all files, four at a time
  python3 Bench/hides.py Smith.cpp  one file
Needs "pip install libclang". Without it the check says so and is skipped."""
import multiprocessing,os,pathlib,subprocess,sys
root=pathlib.Path(__file__).resolve().parents[1];src=root/'Source/Dustwake'
try:from clang import cindex as C
except ImportError:C=None
FLAGS=['-std=c++20','-x','c++','-IBench','-ISaved/Bench/include','-ISource/Dustwake','-DUE_BUILD_SHIPPING=0','-DWITH_EDITORONLY_DATA=0','-DWITH_EDITOR=1','-fno-char8_t','-w','-include','Bench/ue/Actors.h']
# The library comes without the compiler's own headers (stddef.h and the like): they are taken from the clang the bench uses anyway.
try:FLAGS+=['-isystem',subprocess.run(['clang++','-print-resource-dir'],capture_output=True,text=True,check=True).stdout.strip()+'/include']
except (OSError,subprocess.CalledProcessError):pass
def path(c):
    """The namespaces around a declaration, from the outside in; nameless ones are left out, their names belong to the one around them."""
    out=[];p=c.semantic_parent
    while p is not None and p.kind!=C.CursorKind.TRANSLATION_UNIT:
        if p.kind==C.CursorKind.NAMESPACE and p.spelling and 'anonymous' not in p.spelling:out.append(p.spelling)
        p=p.semantic_parent
    return tuple(reversed(out))
def look(name):
    K=C.CursorKind;BODY={K.FUNCTION_DECL,K.CXX_METHOD,K.CONSTRUCTOR,K.DESTRUCTOR,K.FUNCTION_TEMPLATE,K.CONVERSION_FUNCTION};GROUP={K.NAMESPACE,K.CLASS_DECL,K.STRUCT_DECL,K.CLASS_TEMPLATE,K.UNEXPOSED_DECL,K.LINKAGE_SPEC}
    unit=C.Index.create().parse(str(src/name),args=FLAGS)
    broken=[d for d in unit.diagnostics if d.severity>=C.Diagnostic.Error]
    if broken:return [f'{name} does not compile here: {broken[0].spelling}']
    ours=lambda c:c.location.file is not None and str(src) in os.path.abspath(c.location.file.name)
    outer={};brings=[];bodies=[];turn=[0]                                            # turn: the order in which the compiler meets things
    def walk(c,far):
        for k in c.get_children():
            if far and k.location.file is not None and not ours(k):continue
            turn[0]+=1
            if k.kind==K.USING_DIRECTIVE:brings.append((tuple(r.referenced.spelling for r in k.get_children() if r.kind==K.NAMESPACE_REF)[-1:],turn[0]))
            elif k.kind==K.VAR_DECL and k.semantic_parent.kind in(K.NAMESPACE,K.TRANSLATION_UNIT):outer.setdefault(k.spelling,[]).append((path(k),k,turn[0]))
            elif k.kind in BODY and k.is_definition():bodies.append((k,turn[0]))
            elif k.kind in GROUP:walk(k,False)
    walk(unit.cursor,True);out=set()
    for f,when in bodies:
        here=path(f);seen={here[:i] for i in range(len(here)+1)}|{b for b,since in brings if b and since<when};stack=[(f,seen)]
        while stack:
            c,known=stack.pop()
            for k in c.get_children():
                if k.kind==K.USING_DIRECTIVE:known=known|{tuple(r.referenced.spelling for r in k.get_children() if r.kind==K.NAMESPACE_REF)[-1:]}
                if k.kind in(K.VAR_DECL,K.PARM_DECL) and k.spelling in outer and ours(k):
                    for at,o,born in outer[k.spelling]:
                        if at in known and born<when:out.add(f'{pathlib.Path(k.location.file.name).name}:{k.location.line}: {k.spelling} hides {"::".join(at+(o.spelling,))} ({pathlib.Path(o.location.file.name).name}:{o.location.line})')
                stack.append((k,known))
    return sorted(out)
if __name__=='__main__':
    if C is None:print('hidden names: skipped, needs "pip install libclang"');sys.exit(0)
    os.chdir(root);files=sys.argv[1:] or sorted(p.name for p in src.glob('*.cpp'))
    with multiprocessing.Pool(min(int(os.environ.get('JOBS',4)),len(files))) as pool:found=sorted({l for part in pool.imap_unordered(look,files,1) for l in part})
    for l in found:print('HIDES',l)
    print(f'hidden names: {len(files)} files, {len(found)} found');sys.exit(bool(found))
