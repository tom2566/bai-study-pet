"""Cross-build the native Windows x64 application on a Debian 13 x86-64 host.
GCC emits MS-ABI assembly. LLVM MC assembles COFF and binutils links the PE.
No external package download is needed. For Windows, see build.cmd instead.
"""
import ctypes as ct, re, subprocess as sp, os
from pathlib import Path
os.chdir(Path(__file__).resolve().parent.parent)
build=Path('obj')
build.mkdir(exist_ok=True)
def assemble(asm,dest):
    from ctypes.util import find_library
    lib=ct.CDLL(find_library('LLVM-19') or 'libLLVM.so.19.1')
    for x in ("TargetInfo","Target","TargetMC","AsmParser","AsmPrinter"):
        getattr(lib,"LLVMInitializeX86"+x)()
    def f(name,res,*args):
        func=getattr(lib,"LLVM"+name)
        func.argtypes=args
        func.restype=res
        return func
    V,C,I,Z=ct.c_void_p,ct.c_char_p,ct.c_int,ct.c_size_t
    t=V(); msg=C()
    triple=b'x86_64-pc-windows-msvc'
    mod=f('ModuleCreateWithName',V,C)(b'pet')
    f('SetTarget',None,V,C)(mod,triple)
    if f('GetTargetFromTriple',I,C,V,V)(triple,ct.byref(t),ct.byref(msg)):
        raise RuntimeError(msg.value)
    mach=f('CreateTargetMachine',V,V,C,C,C,I,I,I)(t,triple,b"generic",b"",2,0,0)
    code=asm.encode()
    f("SetModuleInlineAsm2",None,V,C,Z)(mod,code,len(code))
    if f("TargetMachineEmitToFile",I,V,V,C,I,V)(mach,mod,os.fsencode(dest),1,ct.byref(msg)):
        raise RuntimeError(msg.value)
    f("DisposeTargetMachine",None,V)(mach)
    f("DisposeModule",None,V)(mod)
def imports(dlls):
    stubs=['.text']
    heads=['.section .idata$2,"dw"']
    look=['.section .idata$4,"dw"']
    iat=['.section .idata$5,"dw"']
    names=['.section .idata$6,"dw"']
    for i,(dll,syms) in enumerate(dlls.items()):
        heads += [f'.rva look{i}', '.long 0,0',f'.rva dll{i},iat{i}']
        names += [f'dll{i}: .asciz "{dll}.dll"']
        look.append(f'look{i}:')
        iat.append(f'iat{i}:')
        for sym in sorted(syms):
            stubs += [f'.globl {sym}',f'{sym}: jmpq *__imp_{sym}(%rip)']
            names += ['.balign 2',f'hn_{sym}: .short 0',f'.asciz "{sym}"']
            look += [f'.rva hn_{sym}', '.long 0']
            iat += [f'__imp_{sym}: .rva hn_{sym}', '.long 0']
        look += ['.quad 0']
        iat += ['.quad 0']
    return '\n'.join(stubs+heads+look+iat+names)+'\n'
def run(*args):
    sp.run(args,check=True)
def cpp(path):
    run('g++','-std=c++17','-mabi=ms','-mno-red-zone','-fshort-wchar',
        '-maccumulate-outgoing-args','-mstringop-strategy=rep_byte','-fstack-clash-protection','-O2','-fno-stack-protector','-fno-exceptions',
        '-fno-asynchronous-unwind-tables','-fno-rtti','-fno-ident','-ffreestanding',
        '-nostdlib','-fPIE','-fplt','-fno-builtin',
        '-fno-tree-loop-distribute-patterns','-fno-threadsafe-statics','-fno-strict-aliasing',
        '-fno-reorder-blocks-and-partition','-fno-common','-Wframe-larger-than=3400',
        '-fno-jump-tables','-Wall','-Wextra','-Wno-missing-field-initializers','-Wno-unused-parameter',
        '-S',path,'-o','obj/app.s')
    s=Path('obj/app.s').read_text().replace('@PLT','')
    s=re.sub(r'^\s*\.(?:type|size|file|ident|hidden|weak|local|section\s+\.note)[^\n]*','',s,flags=re.M)
    s=re.sub(r'\.section\s+\.rodata[^\n]*','.section .rdata,"dr"',s)
    s=re.sub(r'\.section\s+\.data[^\n]*','.data',s)
    s=re.sub(r'\.section\s+\.text[^\n]*','.text',s)
    s=re.sub(r'\.section\s+\.bss[^\n]*','.bss',s)
    s=s.replace('.value\t','.short\t')
    s=re.sub(r'\.comm\s+([^,]+),(\d+),(\d+)', r'.bss\n.balign \3\n\1:\n.zero \2\n',s)
    return s+'\n'
def link(name):
    run('ld','-mi386pep','--subsystem','windows:6.1','--no-insert-timestamp',
        '--nxcompat','--dynamicbase','--high-entropy-va','--enable-reloc-section',
        '--stack','4194304,65536','-s','--entry','start','obj/main.obj','-o',name)
if __name__=='__main__':
    from resources import pack
    code=cpp('src/bai.cpp')
    dlls={}
    for line in Path('src/win.h').read_text().splitlines():
        m=re.match(r'API\((\w+),\s*[^,]+,\s*(\w+)[,)]',line)
        if m and re.search(r'\b'+m[2]+r'\b',code):
            dlls.setdefault(m[1],set()).add(m[2])
    asm=code+imports(dlls)+pack()
    name='Bai.exe'
    Path('obj/coff.s').write_text(asm)
    assemble(asm,'obj/main.obj')
    link(name)
