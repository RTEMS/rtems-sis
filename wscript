# SPDX-License-Identifier: GPL-3.0-or-later
# SIS - SPARC/RISC-V instruction simulator
#
# Copyright (C) 2026 embedded brains GmbH & Co. KG
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <http://www.gnu.org/licenses/>.

import shutil

from waflib import Context

APPNAME = 'sis'
VERSION = '2.30'

SOURCES = [
    'erc32.c',
    'grlib.c',
    'leon3.c',
    'exec.c',
    'func.c',
    'help.c',
    'sparc.c',
    'riscv.c',
    'leon2.c',
    'sis.c',
    'interf.c',
    'remote.c',
    'elf.c',
    'greth.c',
    'tap.c',
    'gr740.c',
    'rv32.c',
]

HEADERS = ['fcntl.h', 'stdlib.h', 'termios.h']


def options(opt):
    opt.load('compiler_c')
    opt.add_option('--enable-l1cache',
                   action='store_true',
                   default=False,
                   help='enable L1 cache emulation')
    opt.add_option('--enable-optimization',
                   action='store',
                   default='2',
                   metavar='LEVEL',
                   help='optimization level passed to -O [default: 2]')
    opt.add_option('--without-readline',
                   action='store_true',
                   default=False,
                   help='use the bundled line editor even if readline exists')


def configure(conf):
    conf.load('compiler_c')

    conf.env.append_value('CFLAGS', ['-O' + conf.options.enable_optimization])
    conf.env.append_value('CFLAGS', ['-g'])
    conf.env.append_value('DEFINES', ['FAST_UART'])

    for header in HEADERS:
        conf.check_cc(header_name=header, mandatory=False)

    if conf.check_endianness() == 'big':
        conf.define('WORDS_BIGENDIAN', 1)

    if conf.options.enable_l1cache:
        conf.define('ENABLE_L1CACHE', 1)

    conf.define('PACKAGE_VERSION', VERSION)

    conf.env.LINENOISE = True
    if not conf.options.without_readline:
        for libs in [['readline'], ['readline', 'tinfo'],
                     ['readline', 'ncurses']]:
            if conf.check_cc(header_name='readline/readline.h',
                             lib=libs,
                             uselib_store='READLINE',
                             define_name='',
                             msg='Checking for readline (-l%s)' %
                             ' -l'.join(libs),
                             mandatory=False):
                conf.define('HAVE_READLINE', 1)
                conf.env.LINENOISE = False
                break

    if conf.env.DEST_OS == 'win32':
        conf.env.append_value('LIB', ['ws2_32', 'kernel32'])

    conf.write_config_header('config.h', remove=False)


def build(bld):
    sources = list(SOURCES)
    if bld.env.LINENOISE:
        sources.append('linenoise.c')

    bld.program(source=sources,
                target='sis',
                includes=['.'],
                use='READLINE',
                lib=['m'])


def dtb(ctx):
    """regenerate rv32dtb.h from rv32.dts"""
    for tool in ['dtc', 'xxd']:
        if shutil.which(tool) is None:
            ctx.fatal('%s is required to regenerate rv32dtb.h' % tool)
    for cmd in ['dtc -O dtb rv32.dts -o rv32.dtb',
                'xxd --include rv32.dtb > rv32dtb.h']:
        if ctx.exec_command(cmd):
            ctx.fatal('failed: %s' % cmd)


class DtbContext(Context.Context):
    cmd = 'dtb'
    fun = 'dtb'
