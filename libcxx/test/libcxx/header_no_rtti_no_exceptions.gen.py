# ===----------------------------------------------------------------------===##
#
# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#
# ===----------------------------------------------------------------------===##

# Every public header must be includable without RTTI, without exceptions and
# without both: LLVM and many other projects are built like that.

# RUN: %{python} %s %{libcxx-dir}/utils
# END.

import sys

sys.path.append(sys.argv[1])
from libcxx.header_information import (
    lit_header_restrictions,
    lit_header_undeprecations,
    public_headers,
)

for header in public_headers:
    print(
        f"""\
//--- {header}.sh.cpp
{lit_header_restrictions.get(header, '')}
{lit_header_undeprecations.get(header, '')}

// RUN: %{{cxx}} %{{flags}} %{{compile_flags}} -fno-rtti -fsyntax-only %s
// RUN: %{{cxx}} %{{flags}} %{{compile_flags}} -fno-exceptions -fsyntax-only %s
// RUN: %{{cxx}} %{{flags}} %{{compile_flags}} -fno-rtti -fno-exceptions -fsyntax-only %s

#include <{header}>
"""
    )
