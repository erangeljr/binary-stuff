/* Demonstrate the binary loader from ../inc/loader.cc by dumping a section */

#include <stdio.h>
#include <stdint.h>
#include <ctype.h>
#include <string>

#include "inc/loader.h"

/** Number of bytes shown on each line of a hex dump. */
static const uint64_t BYTES_PER_LINE = 16;

/**
 * Print a buffer as a hex dump: address, 16 hex bytes, and printable ASCII.
 *
 * @param buffer       Bytes to dump.
 * @param buffer_size  Number of bytes in the buffer.
 * @param base_address Address shown for the first byte (the section's VMA).
 */
static void
hexdump(const uint8_t *buffer, uint64_t buffer_size, uint64_t base_address)
{
  uint64_t line_offset, column;

  for(line_offset = 0; line_offset < buffer_size; line_offset += BYTES_PER_LINE) {
    printf("  0x%016jx  ", (uintmax_t)(base_address + line_offset));

    /* Hex column; pad short final lines so the ASCII column lines up. */
    for(column = 0; column < BYTES_PER_LINE; column++) {
      if(line_offset + column < buffer_size) printf("%02x ", buffer[line_offset + column]);
      else                                   printf("   ");
      if(column == BYTES_PER_LINE / 2 - 1) printf(" ");
    }

    /* ASCII column; non-printable bytes are shown as '.'. */
    printf(" |");
    for(column = 0;
        column < BYTES_PER_LINE && line_offset + column < buffer_size;
        column++) {
      uint8_t byte_value = buffer[line_offset + column];
      printf("%c", isprint(byte_value) ? byte_value : '.');
    }
    printf("|\n");
  }
}

/**
 * Return a short label for a symbol's binding.
 *
 * @param binding Symbol binding.
 * @return "LOCAL", "GLOBAL", "WEAK", or "?" if unknown.
 */
static const char *
binding_name(Symbol::SymbolBind binding)
{
  switch(binding) {
  case Symbol::SYM_BIND_LOCAL:  return "LOCAL";
  case Symbol::SYM_BIND_GLOBAL: return "GLOBAL";
  case Symbol::SYM_BIND_WEAK:   return "WEAK";
  default:                      return "?";
  }
}

/**
 * Print every loaded symbol of one type as a table.
 *
 * @param binary      Loaded binary.
 * @param symbol_type Which symbols to print (functions or data objects).
 * @param title       Heading printed above the table; nothing is printed if
 *                    the binary has no symbols of this type.
 */
static void
print_symbols(Binary *binary, Symbol::SymbolType symbol_type, const char *title)
{
  size_t symbol_index, matching_count;
  Symbol *symbol;

  matching_count = 0;
  for(symbol_index = 0; symbol_index < binary->symbols.size(); symbol_index++) {
    if(binary->symbols[symbol_index].symbol_type == symbol_type) matching_count++;
  }
  if(!matching_count) return;

  printf("%s (%zu)\n", title, matching_count);
  printf("  name                                     addr               type bind\n");
  for(symbol_index = 0; symbol_index < binary->symbols.size(); symbol_index++) {
    symbol = &binary->symbols[symbol_index];
    if(symbol->symbol_type != symbol_type) continue;
    printf("  %-40s 0x%016jx %-4s %s\n",
           symbol->name.c_str(), (uintmax_t)symbol->address,
           symbol_type == Symbol::SYM_TYPE_FUNCTION ? "FUNC" : "DATA",
           binding_name(symbol->binding));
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
  size_t section_index;
  Binary binary;
  Section *section;
  std::string filename;
  std::string section_name;
  int exit_code;

  if(argc < 2) {
    printf("Usage: %s <binary> [section]\n", argv[0]);
    return 1;
  }

  filename.assign(argv[1]);

  if(load_binary(filename, &binary, Binary::BIN_TYPE_AUTO) < 0) {
    return 1;
  }

  printf("loaded binary '%s' %s/%s (%u bits) entry@0x%016jx\n\n",
         binary.filename.c_str(),
         binary.binary_type_name.c_str(), binary.architecture_name.c_str(),
         binary.address_width_bits, (uintmax_t)binary.entry_point_address);

  /* Without a section name, describe the whole binary as before. */
  if(argc < 3) {
    printf("scanned sections\n");
    printf("  vma                size      name                type\n");
    for(section_index = 0; section_index < binary.sections.size(); section_index++) {
      section = &binary.sections[section_index];
      printf("  0x%016jx %-8ju %-20s %s\n",
             (uintmax_t)section->virtual_address, (uintmax_t)section->size_in_bytes,
             section->name.c_str(),
             section->section_type == Section::SEC_TYPE_CODE ? "CODE" : "DATA");
    }

    print_symbols(&binary, Symbol::SYM_TYPE_FUNCTION, "function symbols");
    print_symbols(&binary, Symbol::SYM_TYPE_DATA, "data symbols");

    unload_binary(&binary);
    return 0;
  }

  /* Find the requested section by name. */
  section_name.assign(argv[2]);
  section = NULL;
  for(section_index = 0; section_index < binary.sections.size(); section_index++) {
    if(binary.sections[section_index].name == section_name) {
      section = &binary.sections[section_index];
      break;
    }
  }

  if(!section) {
    fprintf(stderr, "section '%s' not found\n", section_name.c_str());
    fprintf(stderr, "available sections:\n");
    for(section_index = 0; section_index < binary.sections.size(); section_index++) {
      fprintf(stderr, "  %s\n", binary.sections[section_index].name.c_str());
    }
    exit_code = 1;
  } else {
    printf("contents of section '%s' (%s, vma 0x%016jx, %ju bytes)\n",
           section->name.c_str(),
           section->section_type == Section::SEC_TYPE_CODE ? "CODE" : "DATA",
           (uintmax_t)section->virtual_address, (uintmax_t)section->size_in_bytes);
    hexdump(section->contents, section->size_in_bytes, section->virtual_address);
    exit_code = 0;
  }

  unload_binary(&binary);

  return exit_code;
}
