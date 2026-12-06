/* Demonstrate the binary loader from ../inc/loader.cc by dumping a section */

#include <stdio.h>
#include <stdint.h>
#include <ctype.h>
#include <string>

#include "inc/loader.h"

/**
 * Print a buffer as a hex dump: address, 16 hex bytes, and printable ASCII.
 *
 * @param bytes Buffer to dump.
 * @param size  Number of bytes in the buffer.
 * @param base  Address shown for the first byte (the section's VMA).
 */
static void
hexdump(const uint8_t *bytes, uint64_t size, uint64_t base)
{
  uint64_t i, j;

  for(i = 0; i < size; i += 16) {
    printf("  0x%016jx  ", (uintmax_t)(base + i));

    /* Hex column; pad short final lines so the ASCII column lines up. */
    for(j = 0; j < 16; j++) {
      if(i + j < size) printf("%02x ", bytes[i + j]);
      else             printf("   ");
      if(j == 7) printf(" ");
    }

    /* ASCII column; non-printable bytes are shown as '.'. */
    printf(" |");
    for(j = 0; j < 16 && i + j < size; j++) {
      printf("%c", isprint(bytes[i + j]) ? bytes[i + j] : '.');
    }
    printf("|\n");
  }
}

/**
 * Load a binary and describe it. With a section name, dump that section's
 * contents in hex; without one, list all sections and symbols.
 *
 * @param argc Number of command-line arguments.
 * @param argv argv[1] is the binary file, optional argv[2] is a section name.
 * @return 0 on success, or 1 for invalid usage, load failure, or a
 *         section that cannot be found.
 */
int
main(int argc, char *argv[])
{
  size_t i;
  Binary bin;
  Section *sec;
  Symbol *sym;
  std::string fname;
  std::string secname;
  int ret;

  if(argc < 2) {
    printf("Usage: %s <binary> [section]\n", argv[0]);
    return 1;
  }

  fname.assign(argv[1]);

  if(load_binary(fname, &bin, Binary::BIN_TYPE_AUTO) < 0) {
    return 1;
  }

  printf("loaded binary '%s' %s/%s (%u bits) entry@0x%016jx\n\n",
         bin.filename.c_str(),
         bin.type_str.c_str(), bin.arch_str.c_str(),
         bin.bits, (uintmax_t)bin.entry);

  /* Without a section name, describe the whole binary as before. */
  if(argc < 3) {
    printf("scanned sections\n");
    printf("  vma                size      name                type\n");
    for(i = 0; i < bin.sections.size(); i++) {
      sec = &bin.sections[i];
      printf("  0x%016jx %-8ju %-20s %s\n",
             (uintmax_t)sec->vma, (uintmax_t)sec->size, sec->name.c_str(),
             sec->type == Section::SEC_TYPE_CODE ? "CODE" : "DATA");
    }

    if(bin.symbols.size() > 0) {
      printf("scanned symbol tables\n");
      printf("  name                                     addr               type\n");
      for(i = 0; i < bin.symbols.size(); i++) {
        sym = &bin.symbols[i];
        printf("  %-40s 0x%016jx %s\n",
               sym->name.c_str(), (uintmax_t)sym->addr,
               (sym->type & Symbol::SYM_TYPE_FUNC) ? "FUNC" : "");
      }
    }

    unload_binary(&bin);
    return 0;
  }

  /* Find the requested section by name. */
  secname.assign(argv[2]);
  sec = NULL;
  for(i = 0; i < bin.sections.size(); i++) {
    if(bin.sections[i].name == secname) {
      sec = &bin.sections[i];
      break;
    }
  }

  if(!sec) {
    fprintf(stderr, "section '%s' not found\n", secname.c_str());
    fprintf(stderr, "available sections:\n");
    for(i = 0; i < bin.sections.size(); i++) {
      fprintf(stderr, "  %s\n", bin.sections[i].name.c_str());
    }
    ret = 1;
  } else {
    printf("contents of section '%s' (%s, vma 0x%016jx, %ju bytes)\n",
           sec->name.c_str(),
           sec->type == Section::SEC_TYPE_CODE ? "CODE" : "DATA",
           (uintmax_t)sec->vma, (uintmax_t)sec->size);
    hexdump(sec->bytes, sec->size, sec->vma);
    ret = 0;
  }

  unload_binary(&bin);

  return ret;
}