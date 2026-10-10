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
#include <inttypes.h>
#include "sis.h"

/* The fields of an ELF32 or ELF64 file which the loader reads */

struct elf_header
{
  uint32 e_machine;
  uint64 e_entry;
  uint64 e_phoff;
  uint32 e_phentsize;
  uint32 e_phnum;
};

struct elf_phdr
{
  uint32 p_type;
  uint64 p_offset;
  uint64 p_paddr;
  uint64 p_filesz;
};

struct elf_file
{
  FILE *fp;
  struct elf_header ehdr;
  int arch;
  int cpu;
  int bswap;
  int class64;
};

static struct elf_file efile;

static uint16
elf_16 (uint16 x)
{
  return efile.bswap ? SWAP_UINT16 (x) : x;
}

static uint32
elf_32 (uint32 x)
{
  return efile.bswap ? SWAP_UINT32 (x) : x;
}

static uint64
elf_64 (uint64 x)
{
  if (efile.bswap)
    return ((uint64) SWAP_UINT32 ((uint32) x) << 32) |
	   SWAP_UINT32 ((uint32) (x >> 32));
  return x;
}

static int
read_elf_header (FILE *fp)
{
  unsigned char ident[EI_NIDENT];
  struct elf_header ehdr;

  fseek (fp, 0, SEEK_SET);
  if (fread (ident, sizeof (ident), 1, fp) != 1)
    {
      return (-1);
    }
  efile.fp = fp;

  if ((ident[EI_MAG0] != 0x7f) ||
      strncmp ((char *) &ident[EI_MAG1], "ELF", 3) != 0)
    {
      return (-1);
    }
#ifdef HOST_LITTLE_ENDIAN
  efile.bswap = (ident[EI_DATA] == ELFDATA2MSB);
#else
  efile.bswap = (ident[EI_DATA] == ELFDATA2LSB);
#endif

  fseek (fp, 0, SEEK_SET);
  if (ident[EI_CLASS] == ELFCLASS64)
    {
      Elf64_Ehdr e;

      if (fread (&e, sizeof (e), 1, fp) != 1)
	return (-1);
      efile.class64 = 1;
      ehdr.e_machine = elf_16 (e.e_machine);
      ehdr.e_entry = elf_64 (e.e_entry);
      ehdr.e_phoff = elf_64 (e.e_phoff);
      ehdr.e_phentsize = elf_16 (e.e_phentsize);
      ehdr.e_phnum = elf_16 (e.e_phnum);
    }
  else if (ident[EI_CLASS] == ELFCLASS32)
    {
      Elf32_Ehdr e;

      if (fread (&e, sizeof (e), 1, fp) != 1)
	return (-1);
      efile.class64 = 0;
      ehdr.e_machine = elf_16 (e.e_machine);
      ehdr.e_entry = elf_32 (e.e_entry);
      ehdr.e_phoff = elf_32 (e.e_phoff);
      ehdr.e_phentsize = elf_16 (e.e_phentsize);
      ehdr.e_phnum = elf_16 (e.e_phnum);
    }
  else
    {
      printf ("Unknown ELF class (%d)\n", ident[EI_CLASS]);
      return (-1);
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

  /* Only a RISC-V executable may be an ELF64 file */
  if (efile.class64 && (efile.arch != CPU_RISCV))
    {
      printf ("Only 32-bit ELF supported!\n");
      return (-1);
    }

  /* The simulated physical address space has 32 bits */
  if (ehdr.e_entry >> 32)
    {
      printf ("Entry point 0x%" PRIx64 " out of range\n", ehdr.e_entry);
      return (-1);
    }

  efile.ehdr = ehdr;
  ebase.cpu = efile.cpu;
  ebase.arch = efile.arch;
  ebase.xlen = efile.class64 ? 64 : 32;
  return (ehdr.e_entry);
}

static int
read_elf_phdr (uint32 i, struct elf_phdr *ph)
{
  struct elf_header *ehdr = &efile.ehdr;
  FILE *fp = efile.fp;

  fseek (fp, ehdr->e_phoff + (i * ehdr->e_phentsize), SEEK_SET);
  if (efile.class64)
    {
      Elf64_Phdr p;

      if (fread (&p, sizeof (p), 1, fp) != 1)
	return (-1);
      ph->p_type = elf_32 (p.p_type);
      ph->p_offset = elf_64 (p.p_offset);
      ph->p_paddr = elf_64 (p.p_paddr);
      ph->p_filesz = elf_64 (p.p_filesz);
    }
  else
    {
      Elf32_Phdr p;

      if (fread (&p, sizeof (p), 1, fp) != 1)
	return (-1);
      ph->p_type = elf_32 (p.p_type);
      ph->p_offset = elf_32 (p.p_offset);
      ph->p_paddr = elf_32 (p.p_paddr);
      ph->p_filesz = elf_32 (p.p_filesz);
    }
  return 0;
}

static int
read_elf_body ()
{
  struct elf_header ehdr = efile.ehdr;
  struct elf_phdr ph;
  char *mem = NULL;
  int res = -1;
  uint32 *memw, i, j, words;
  int bswap = efile.bswap;
  FILE *fp = efile.fp;

  for (i = 0; i < ehdr.e_phnum; i++)
    {
      if (read_elf_phdr (i, &ph) != 0)
	{
	  goto out;
	}

      if ((ph.p_type != PT_LOAD) || (ph.p_filesz == 0))
	continue;

      if ((ph.p_paddr >> 32) || ((ph.p_paddr + ph.p_filesz) >> 32))
	{
	  printf ("segment: %d at 0x%" PRIx64 " out of range\n", i,
		  ph.p_paddr);
	  goto out;
	}
      if (sis_verbose)
	printf ("segment: %d at 0x%x, size %d bytes\n", i, (uint32) ph.p_paddr,
		(uint32) ph.p_filesz);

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
      ms->sis_memory_write ((uint32) ph.p_paddr, mem, words * 4);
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
