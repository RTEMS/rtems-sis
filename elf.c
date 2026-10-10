/* SPDX-License-Identifier: GPL-3.0-or-later */
/* This file is part of SIS (SPARC/RISCV instruction simulator)

   Copyright (C) 2019 Free Software Foundation, Inc.
   Contributed by Jiri Gaisler, Sweden.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* Very simple ELF program loader, only tested with RTEMS */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef WIN32
#include <winsock.h>
#else
#include <netinet/in.h>
#endif
#include <elf.h>
#include <ctype.h>
#include "sis.h"

struct elf_file
{
  FILE *fp;
  Elf32_Ehdr ehdr;
  int arch;
  int cpu;
  int bswap;
};

static struct elf_file efile;

static int
read_elf_header (FILE *fp)
{
  Elf32_Ehdr ehdr;

  fseek (fp, 0, SEEK_SET);
  if (fread (&ehdr, sizeof (ehdr), 1, fp) != 1)
    {
      return (-1);
    }
  efile.fp = fp;

  if ((ehdr.e_ident[EI_MAG0] != 0x7f) ||
      strncmp ((char *) &ehdr.e_ident[EI_MAG1], "ELF", 3) != 0)
    {
      return (-1);
    }
#ifdef HOST_LITTLE_ENDIAN
  efile.bswap = (ehdr.e_ident[EI_DATA] == ELFDATA2MSB);
#else
  efile.bswap = (ehdr.e_ident[EI_DATA] == ELFDATA2LSB);
#endif
  if (efile.bswap)
    {
      ehdr.e_entry = SWAP_UINT32 (ehdr.e_entry);
      ehdr.e_phoff = SWAP_UINT32 (ehdr.e_phoff);
      ehdr.e_phnum = SWAP_UINT16 (ehdr.e_phnum);
      ehdr.e_phentsize = SWAP_UINT16 (ehdr.e_phentsize);
      ehdr.e_machine = SWAP_UINT16 (ehdr.e_machine);
    }

  switch (ehdr.e_machine)
    {
    case EM_SPARC:
      if (sis_verbose)
	printf ("SPARC executable\n");
      efile.arch = CPU_SPARC;
      if (ehdr.e_entry == 0)
	efile.cpu = CPU_LEON4;
      else if (ehdr.e_entry == 0x40000000)
	efile.cpu = CPU_LEON3;
      else if (ehdr.e_entry == 0x2000000)
	efile.cpu = CPU_ERC32;
      break;
    case EM_RISCV:
      if (sis_verbose)
	printf ("RISCV executable\n");
      efile.arch = CPU_RISCV;
      if (ehdr.e_entry == 0x40000000)
	efile.cpu = CPU_LEON3;
      else if (ehdr.e_entry == 0x80000000)
	efile.cpu = CPU_RISCV;
      break;
    default:
      printf ("Unknown architecture (%d)\n", ehdr.e_machine);
      return (-1);
    }

  if (ehdr.e_ident[EI_CLASS] != 1)
    {
      printf ("Only 32-bit ELF supported!\n");
      return (-1);
    }
  efile.ehdr = ehdr;
  ebase.cpu = efile.cpu;
  ebase.arch = efile.arch;
  return (ehdr.e_entry);
}

static int
read_elf_body ()
{
  Elf32_Ehdr ehdr = efile.ehdr;
  Elf32_Phdr ph;
  char *mem = NULL;
  int res = -1;
  uint32 *memw, i, j, words;
  int bswap = efile.bswap;
  FILE *fp = efile.fp;

  for (i = 0; i < ehdr.e_phnum; i++)
    {
      fseek (fp, ehdr.e_phoff + (i * ehdr.e_phentsize), SEEK_SET);
      if (fread (&ph, sizeof (ph), 1, fp) != 1)
	{
	  goto out;
	}
      if (bswap)
	{
	  ph.p_type = SWAP_UINT32 (ph.p_type);
	  ph.p_offset = SWAP_UINT32 (ph.p_offset);
	  ph.p_paddr = SWAP_UINT32 (ph.p_paddr);
	  ph.p_filesz = SWAP_UINT32 (ph.p_filesz);
	}

      if ((ph.p_type != PT_LOAD) || (ph.p_filesz == 0))
	continue;

      if (sis_verbose)
	printf ("segment: %d at 0x%x, size %d bytes\n", i, ph.p_paddr,
		ph.p_filesz);

      /* Zeros pad the last word of the segment */
      words = (ph.p_filesz + 3) / 4;
      mem = calloc (words, 4);
      if (mem == NULL)
	{
	  goto out;
	}
      fseek (fp, ph.p_offset, SEEK_SET);
      if (fread (mem, ph.p_filesz, 1, fp) != 1)
	{
	  goto out;
	}
      memw = (uint32 *) mem;
      if (bswap)
	for (j = 0; j < words; j++)
	  memw[j] = SWAP_UINT32 (memw[j]);
      ms->sis_memory_write (ph.p_paddr, mem, words * 4);
      free (mem);
      mem = NULL;
    }

  res = ehdr.e_entry;

out:
  free (mem);
  return res;
}

int
elf_load (char *fname, int load)
{
  FILE *fp;
  int res;

  if ((fp = fopen (fname, "rb")) == NULL)
    {
      printf ("file not found\n");
      return (-1);
    }

  res = read_elf_header (fp);
  if (res == -1)
    printf ("File read error\n");

  else if (load)
    {
      res = read_elf_body ();
      if (res == -1)
	printf ("File read error\n");
      else
	printf (" Loaded %s, entry 0x%08x\n", fname, res);
    }
  fclose (fp);
  return res;
}
