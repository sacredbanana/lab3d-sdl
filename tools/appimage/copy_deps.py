#!/usr/bin/env python3

import sys
import re
import time
import os
import argparse
import subprocess
import traceback
import logging
import shutil
from pathlib import Path
from collections import deque
from dataclasses import dataclass, field

BLACKLIST = {'libc', 'libstdc++', 'libm', 'libdl', 'libpthread', 'libGL', 'libGLU'}

@dataclass
class ELF:
    name:str
    path:Path
    deps:list|None = field(default=None, repr=False, init=False)
    required_by:list = field(default_factory=list, repr=False, init=False)
    dep_chain:tuple = field(default=(), repr=False, init=False)
    stem:str = field(default='', repr=False, init=False)
    package:str = field(default='', repr=False, init=False)
    exists:bool = False

    def __post_init__(self):
        if m := re.match(r'^(.*?)\.so', self.name):
            self.stem = m.group(1)
        else:
            self.stem = self.name

    def blacklist(self):
        if self.stem in BLACKLIST:
            return True

        if self.name.startswith('ld-'):
            return True

        return False

    def find_deps(self):
        deps = []
        res = subprocess.run(['readelf', '-d', self.path], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=True, encoding='utf-8')
        for line in res.stdout.splitlines():
            if m := re.match(r'.*\(NEEDED\).*\[(.*?)\]', line):
                dep = m.group(1)
                if '.so' in dep:
                    deps.append(dep)
        deps.sort()
        self.deps = deps

    def find_path(self, cc, library_paths):
        for libdir in library_paths:
            path = libdir / self.name
            if path.exists():
                self.path = path
                self.exists = True
                return

        cc_args = [cc, f'-print-file-name={self.name}']
        res = subprocess.run(cc_args, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=True, encoding='utf-8')
        self.path = Path(res.stdout.rstrip())
        self.exists = self.path.exists()

    def find_package(self):
        res = subprocess.run(['dpkg', '-S', self.path.resolve()], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False, encoding='utf-8')
        return res.stdout.strip()

class DependencyFinder:
    def __init__(self, cc, library_search_paths):
        self.cc = cc
        self.library_search_paths = library_search_paths
        self.lib_by_name = {}
        self.copy_libs = []
        self.not_found = set()

    def get_library(self, name):
        lib = self.lib_by_name.get(name)
        if not lib:
            lib = ELF(name, Path(name))
            lib.find_path(self.cc, self.library_search_paths)
            self.lib_by_name[name] = lib
        return lib

    def resolve_dependencies(self, bases):
        queue = deque(bases)

        while queue:
            cur_elf = queue.popleft()
            cur_elf.find_deps()

            for dep in cur_elf.deps:
                lib = self.get_library(dep)
                if not lib.exists:
                    self.not_found.add(dep)
                    continue

                lib.required_by.append(cur_elf.name)
                if not lib.dep_chain:
                    lib.dep_chain =  cur_elf.dep_chain + (cur_elf.name,)

                if lib.deps is None and not lib.blacklist():
                    lib.deps = []
                    self.copy_libs.append(lib)
                    queue.append(lib)

    def resolve_packages(self):
        dpkg_args = ['dpkg-query', '-S']
        lib_by_abspath = {}
        for lib in self.copy_libs:
            abspath = lib.path.resolve()
            lib_by_abspath[abspath] = lib
            dpkg_args.append(abspath)

        res = subprocess.run(dpkg_args, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False, encoding='utf-8')
        for line in res.stdout.splitlines():
            if m := re.match(r'^(.*): (.*)', line):
                pkg_name = m.group(1)
                path = Path(m.group(2))
                lib = lib_by_abspath.get(path)
                if lib:
                    lib.package = pkg_name

def main():
    p = argparse.ArgumentParser(description='Find and copy all dependencies of one or more ELF binaries')
    p.add_argument('binaries', nargs='+', type=Path, help='Base ELF binaries')
    p.add_argument('--cc', default='gcc', help='C compiler command (used to find libraries)')
    p.add_argument('-L', '--search-path', type=Path, action='append', help='Additional path to search for libraries')
    p.add_argument('--pkg', action='store_true', help='Run dpkg-query on all dependencies to find package names')
    p.add_argument('-d', '--dest', type=Path, metavar='PATH', help='Copy dependencies to PATH')
    args = p.parse_args()

    bases = [ELF(path.name, path) for path in args.binaries]

    df = DependencyFinder(args.cc, args.search_path or [])
    df.resolve_dependencies(bases)

    # These are expected so don't report them
    df.not_found.discard('ld-linux-x86-64.so.2')
    df.not_found.discard('ld-linux.so.2')

    if df.not_found:
        print('Not found:')
        for lib in sorted(df.not_found):
            print(f'   {lib}')
        print()

    df.copy_libs.sort(key=lambda l: l.dep_chain)
    max_stem = max(len(lib.stem) for lib in df.copy_libs)

    print('Dependency chains:')
    for lib in df.copy_libs:
        print(f'   {lib.stem.ljust(max_stem)} : {" -> ".join(lib.dep_chain)}')
    print()

    if args.pkg:
        df.resolve_packages()
        print('Packages:')
        for lib in df.copy_libs:
            print(f'  {lib.stem.ljust(max_stem)} = {lib.package}')
        print()

    if args.dest:
        args.dest.mkdir(parents=True, exist_ok=True)
        for lib in df.copy_libs:
            dest_path = args.dest / lib.name
            print(f'copy {lib.path} -> {dest_path}')
            shutil.copy2(lib.path, dest_path)

if __name__ == '__main__':
    main()
