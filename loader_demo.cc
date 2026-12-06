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
 * Return a short label for a symbol's binding.
 *
 * @param bind Symbol binding.
 * @return "LOCAL", "GLOBAL", "WEAK", or "?" if unknown.
 */
static const char *
bind_str(Symbol::SymbolBind bind)
{
  switch(bind) {
  case Symbol::SYM_BIND_LOCAL:  return "LOCAL";
  case Symbol::SYM_BIND_GLOBAL: return "GLOBAL";
  case Symbol::SYM_BIND_WEAK:   return "WEAK";
  default:                      return "?";
  }
}

/**
 * Print every loaded symbol of one type as a table.
 *
 * @param bin   Loaded binary.
 * @param type  Which symbols to print (functions or data objects).
 * @param title Heading printed above the table; nothing is printed if the
 *              binary has no symbols of this type.
 */
static void
print_symbols(Binary *bin, Symbol::SymbolType type, const char *title)
{
  size_t i, count;
  Symbol *sym;

  count = 0;
  for(i = 0; i < bin->symbols.size(); i++) {
    if(bin->symbols[i].type == type) count++;
  }
  if(!count) return;

  printf("%s (%zu)\n", title, count);
  printf("  name                                     addr               type bind\n");
  for(i = 0; i < bin->symbols.size(); i++) {
    sym = &bin->symbols[i];
    if(sym->type != type) continue;
    printf("  %-40s 0x%016jx %-4s %s\n",
           sym->name.c_str(), (uintmax_t)sym->addr,
           type == Symbol::SYM_TYPE_FUNC ? "FUNC" : "DATA",
           bind_str(sym->bind));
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

    print_symbols(&bin, Symbol::SYM_TYPE_FUNC, "function symbols");
    print_symbols(&bin, Symbol::SYM_TYPE_DATA, "data symbols");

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