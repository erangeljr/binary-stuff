#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include <string>
#include <vector>
#include <map>

#include <bfd.h>
#include "loader.h"


/* Per-name bookkeeping used to resolve weak symbols while loading.  Shared
 * by the static and dynamic symbol passes so that a definition in either
 * table can override a weak one seen earlier in the other. */
struct SymbolSlot {
  size_t symbol_position;  /* Position of the kept symbol in Binary::symbols. */
  bool   is_weak;          /* Whether the kept symbol is a weak definition.   */
  bool   is_undefined;     /* Whether the kept symbol is only a reference.    */
};
typedef std::map<std::string, SymbolSlot> SymbolIndex;


/**
 * Translate libbfd symbol flags into the loader's symbol binding.
 *
 * @param bfd_symbol The libbfd symbol.
 * @return The symbol's binding; undefined non-weak references are global.
 */
static Symbol::SymbolBind
binding_from_bfd_flags(asymbol *bfd_symbol)
{
  if(bfd_symbol->flags & BSF_WEAK)                      return Symbol::SYM_BIND_WEAK;
  if(bfd_symbol->flags & (BSF_GLOBAL | BSF_GNU_UNIQUE)) return Symbol::SYM_BIND_GLOBAL;
  if(bfd_symbol->flags & BSF_LOCAL)                     return Symbol::SYM_BIND_LOCAL;
  if(bfd_is_und_section(bfd_symbol->section))           return Symbol::SYM_BIND_GLOBAL;
  return Symbol::SYM_BIND_UNKNOWN;
}


/**
 * Classify a libbfd symbol as a function or a data object.
 *
 * @param bfd_symbol The libbfd symbol.
 * @param classified_type Receives SYM_TYPE_FUNCTION or SYM_TYPE_DATA.
 * @return true if the symbol is a function or data object and should be
 *         loaded; false for every other kind (sections, files, etc.).
 */
static bool
classify_bfd_symbol(asymbol *bfd_symbol, Symbol::SymbolType *classified_type)
{
  if(bfd_symbol->flags & BSF_FUNCTION) {
    *classified_type = Symbol::SYM_TYPE_FUNCTION;
    return true;
  }
  if(bfd_symbol->flags & BSF_OBJECT) {
    *classified_type = Symbol::SYM_TYPE_DATA;
    return true;
  }
  return false;
}


/**
 * Add a function or data symbol to the binary, applying weak-symbol
 * override rules.
 *
 * Only defined global symbols take part in overriding; local symbols are
 * always added, because two static functions or variables with the same
 * name in different source files are distinct.  For a global name:
 *   - the first definition is added and remembered;
 *   - a later definition replaces a kept weak definition in place, so only
 *     the latest version survives;
 *   - a later weak definition never replaces a kept regular (strong) one;
 *   - a later strong definition at the same address as a kept strong one
 *     is a duplicate of the same symbol (for example, listed in both
 *     .symtab and .dynsym) and is skipped;
 *   - a later strong definition at a different address is a distinct
 *     symbol version (e.g. memcpy@GLIBC_2.2.5 vs memcpy@@GLIBC_2.14) and
 *     is added as its own entry.
 * Undefined symbols (imports) are references, not definitions: they are
 * added only if no definition of that name has been seen, and they never
 * replace one.
 *
 * Names are matched without their "@VERSION" / "@@VERSION" suffix, because
 * libbfd reports the same symbol as "stdout@GLIBC_2.2.5" in .symtab but as
 * plain "stdout" in .dynsym.
 *
 * @param binary Output structure receiving the symbol.
 * @param bfd_symbol The libbfd symbol to add.
 * @param symbol_kind Whether the symbol is a function or a data object.
 * @param name_index Name-to-slot map shared across symbol tables.
 */
static void
add_symbol(Binary *binary, asymbol *bfd_symbol, Symbol::SymbolType symbol_kind,
           SymbolIndex &name_index)
{
  Symbol *symbol;
  std::string symbol_name(bfd_symbol->name);
  bool is_weak      = (bfd_symbol->flags & BSF_WEAK) != 0;
  bool is_global    = (bfd_symbol->flags & (BSF_GLOBAL | BSF_WEAK | BSF_GNU_UNIQUE)) != 0;
  bool is_undefined = bfd_is_und_section(bfd_symbol->section);
  std::string lookup_key = symbol_name.substr(0, symbol_name.find('@'));
  bool is_first_sighting = false;
  SymbolIndex::iterator existing_entry;

  if(is_global || is_undefined) {
    existing_entry = name_index.find(lookup_key);
    if(existing_entry == name_index.end()) {
      is_first_sighting = true;  /* Remember this entry below. */
    } else {
      if(is_undefined) {
        return;  /* A reference never replaces anything already kept. */
      }
      symbol = &binary->symbols[existing_entry->second.symbol_position];
      if(existing_entry->second.is_weak || existing_entry->second.is_undefined) {
        /* Override the weak (or undefined placeholder) symbol in place. */
        symbol->symbol_type = symbol_kind;
        symbol->binding = binding_from_bfd_flags(bfd_symbol);
        symbol->address = bfd_asymbol_value(bfd_symbol);
        existing_entry->second.is_weak      = is_weak;
        existing_entry->second.is_undefined = false;
        return;
      }
      /* The kept symbol is strong.  Weak definitions and duplicates of the
       * same symbol are dropped; another version is kept separately. */
      if(is_weak || symbol->address == bfd_asymbol_value(bfd_symbol)) {
        return;
      }
    }
  }

  binary->symbols.push_back(Symbol());
  symbol = &binary->symbols.back();
  symbol->symbol_type = symbol_kind;
  symbol->binding = binding_from_bfd_flags(bfd_symbol);
  symbol->name = symbol_name;
  symbol->address = is_undefined ? 0 : bfd_asymbol_value(bfd_symbol);

  if(is_first_sighting) {
    SymbolSlot new_slot;
    new_slot.symbol_position = binary->symbols.size() - 1;
    new_slot.is_weak         = is_weak && !is_undefined;
    new_slot.is_undefined    = is_undefined;
    name_index[lookup_key] = new_slot;
  }
}


/**
 * Open a file with libbfd and verify that it contains a supported object
 * format.  The caller owns the returned bfd handle and must close it.
 *
 * @param filename Path to the binary to open.
 * @return An initialized BFD handle, or NULL if the file cannot be opened.
 */
static bfd*
open_bfd(std::string &filename)
{
  static int bfd_initialized = 0;

  bfd *bfd_handle;

  /* Initialize libbfd once for the lifetime of this process. */
  if(!bfd_initialized) {
    bfd_init();
    bfd_initialized = 1;
  }

  bfd_handle = bfd_openr(filename.c_str(), NULL);
  if(!bfd_handle) {
    fprintf(stderr, "failed to open binary '%s' (%s)\n",
            filename.c_str(), bfd_errmsg(bfd_get_error()));
    return NULL;
  }

  if(!bfd_check_format(bfd_handle, bfd_object)) {
    fprintf(stderr, "file '%s' does not look like an executable (%s)\n",
            filename.c_str(), bfd_errmsg(bfd_get_error()));
    return NULL;
  }

  /* Some versions of bfd_check_format pessimistically set a wrong_format
   * error before detecting the format, and then neglect to unset it once
   * the format has been detected. We unset it manually to prevent problems. */
  bfd_set_error(bfd_error_no_error);

  if(bfd_get_flavour(bfd_handle) == bfd_target_unknown_flavour) {
    fprintf(stderr, "unrecognized format for binary '%s' (%s)\n",
            filename.c_str(), bfd_errmsg(bfd_get_error()));
    return NULL;
  }

  return bfd_handle;
}


/**
 * Load function and data symbols from the regular symbol table.
 *
 * Missing or unreadable symbol tables are reported to stderr and result in
 * failure only for this symbol-loading pass.
 *
 * @param bfd_handle BFD handle for the binary.
 * @param binary Output structure receiving discovered function and data symbols.
 * @param name_index Weak-symbol bookkeeping shared with the dynamic pass.
 * @return Zero on success, or -1 if the symbol table cannot be read.
 */
static int
load_symbols_bfd(bfd *bfd_handle, Binary *binary, SymbolIndex &name_index)
{
  int result;
  long table_size_bytes, symbol_count, symbol_number;
  asymbol **bfd_symbol_table;
  Symbol::SymbolType symbol_kind;

  bfd_symbol_table = NULL;

  /* This bound includes storage for the symbol table entries themselves. */
  table_size_bytes = bfd_get_symtab_upper_bound(bfd_handle);
  if(table_size_bytes < 0) {
    fprintf(stderr, "failed to read symtab (%s)\n",
            bfd_errmsg(bfd_get_error()));
    goto fail;
  } else if(table_size_bytes) {
    bfd_symbol_table = (asymbol**)malloc(table_size_bytes);
    if(!bfd_symbol_table) {
      fprintf(stderr, "out of memory\n");
      goto fail;
    }
    /* Canonicalize the table before copying entries into our data model. */
    symbol_count = bfd_canonicalize_symtab(bfd_handle, bfd_symbol_table);
    if(symbol_count < 0) {
      fprintf(stderr, "failed to read symtab (%s)\n",
              bfd_errmsg(bfd_get_error()));
      goto fail;
    }
    /* Keep functions and data objects, both local and global. */
    for(symbol_number = 0; symbol_number < symbol_count; symbol_number++) {
      if(classify_bfd_symbol(bfd_symbol_table[symbol_number], &symbol_kind)) {
        add_symbol(binary, bfd_symbol_table[symbol_number], symbol_kind, name_index);
      }
    }
  }

  result = 0;
  goto cleanup;

fail:
  result = -1;

cleanup:
  if(bfd_symbol_table) free(bfd_symbol_table);

  return result;
}


/**
 * Load function and data symbols from the dynamic symbol table.
 *
 * Dynamic symbols are useful for binaries whose normal symbol table is
 * stripped or absent.
 *
 * @param bfd_handle BFD handle for the binary.
 * @param binary Output structure receiving discovered function and data symbols.
 * @param name_index Weak-symbol bookkeeping shared with the static pass.
 * @return Zero on success, or -1 if the dynamic symbol table cannot be read.
 */
static int
load_dynsym_bfd(bfd *bfd_handle, Binary *binary, SymbolIndex &name_index)
{
  int result;
  long table_size_bytes, symbol_count, symbol_number;
  asymbol **bfd_dynamic_table;
  Symbol::SymbolType symbol_kind;

  bfd_dynamic_table = NULL;

  /* Query first so that a missing dynamic table can be distinguished from
   * an allocation-sized table. */
  table_size_bytes = bfd_get_dynamic_symtab_upper_bound(bfd_handle);
  if(table_size_bytes < 0) {
    fprintf(stderr, "failed to read dynamic symtab (%s)\n",
            bfd_errmsg(bfd_get_error()));
    goto fail;
  } else if(table_size_bytes) {
    bfd_dynamic_table = (asymbol**)malloc(table_size_bytes);
    if(!bfd_dynamic_table) {
      fprintf(stderr, "out of memory\n");
      goto fail;
    }
    /* Convert dynamic symbols into the loader's stable Symbol representation. */
    symbol_count = bfd_canonicalize_dynamic_symtab(bfd_handle, bfd_dynamic_table);
    if(symbol_count < 0) {
      fprintf(stderr, "failed to read dynamic symtab (%s)\n",
              bfd_errmsg(bfd_get_error()));
      goto fail;
    }
    /* Filter dynamic entries to retain only functions and data objects. */
    for(symbol_number = 0; symbol_number < symbol_count; symbol_number++) {
      if(classify_bfd_symbol(bfd_dynamic_table[symbol_number], &symbol_kind)) {
        add_symbol(binary, bfd_dynamic_table[symbol_number], symbol_kind, name_index);
      }
    }
  }

  result = 0;
  goto cleanup;

fail:
  result = -1;

cleanup:
  if(bfd_dynamic_table) free(bfd_dynamic_table);

  return result;
}


/**
 * Copy all code and data sections from a BFD object into a Binary structure.
 *
 * Sections of other types are ignored.  On allocation or read failure, the
 * partially populated binary must be released by its caller.
 *
 * @param bfd_handle BFD handle for the binary.
 * @param binary Output structure receiving section data.
 * @return Zero on success, or -1 if a section cannot be allocated or read.
 */
static int
load_sections_bfd(bfd *bfd_handle, Binary *binary)
{
  int section_flags;
  uint64_t section_vma, section_size;
  const char *section_name;
  asection *current_bfd_section;
  Section *section;
  Section::SectionType section_type;

  /* libbfd exposes sections as a linked list in the binary's section table. */
  for(current_bfd_section = bfd_handle->sections;
      current_bfd_section;
      current_bfd_section = current_bfd_section->next) {
    section_flags = bfd_section_flags(current_bfd_section);

    section_type = Section::SEC_TYPE_NONE;
    if(section_flags & SEC_CODE) {
      section_type = Section::SEC_TYPE_CODE;
    } else if(section_flags & SEC_DATA) {
      section_type = Section::SEC_TYPE_DATA;
    } else {
      continue;
    }

    section_vma  = bfd_section_vma(current_bfd_section);
    section_size = bfd_section_size(current_bfd_section);
    section_name = bfd_section_name(current_bfd_section);
    if(!section_name) section_name = "<unnamed>";

    binary->sections.push_back(Section());
    section = &binary->sections.back();

    section->owning_binary = binary;
    section->name   = std::string(section_name);
    section->section_type   = section_type;
    section->virtual_address    = section_vma;
    section->size_in_bytes   = section_size;
    section->contents  = (uint8_t*)malloc(section_size);
    if(!section->contents) {
      fprintf(stderr, "out of memory\n");
      return -1;
    }

    /* Copy raw section contents so it remains usable after BFD is closed. */
    if(!bfd_get_section_contents(bfd_handle, current_bfd_section,
                                 section->contents, 0, section_size)) {
      fprintf(stderr, "failed to read section '%s' (%s)\n",
              section_name, bfd_errmsg(bfd_get_error()));
      return -1;
    }
  }

  return 0;
}


/**
 * Populate a Binary structure using libbfd.
 *
 * This function identifies the binary format and architecture, loads the
 * best-effort symbol tables, and copies readable code and data sections.
 *
 * @param filename Path to the binary file.
 * @param binary Output structure receiving the loaded binary metadata and data.
 * @param requested_type Requested binary type hint (currently handled through BFD).
 * @return Zero on success, or -1 if the binary cannot be loaded or is unsupported.
 */
static int
load_binary_bfd(std::string &filename, Binary *binary,
                Binary::BinaryType requested_type)
{
  int result;
  bfd *bfd_handle;
  const bfd_arch_info_type *arch_info;

  (void)requested_type;  /* Format is detected by BFD; the hint is unused. */

  bfd_handle = NULL;

  bfd_handle = open_bfd(filename);
  if(!bfd_handle) {
    goto fail;
  }

  /* Preserve both the original filename and the entry point reported by BFD. */
  binary->filename = std::string(filename);
  binary->entry_point_address    = bfd_get_start_address(bfd_handle);

  /* Record the on-disk format and normalize the supported flavors. */
  binary->binary_type_name = std::string(bfd_handle->xvec->name);
  switch(bfd_handle->xvec->flavour) {
  case bfd_target_elf_flavour:
    binary->binary_type = Binary::BIN_TYPE_ELF;
    break;
  case bfd_target_coff_flavour:
    binary->binary_type = Binary::BIN_TYPE_PE;
    break;
  case bfd_target_unknown_flavour:
  default:
    fprintf(stderr, "unsupported binary type (%s)\n", bfd_handle->xvec->name);
    goto fail;
  }

  /* Normalize architecture metadata to the architectures the loader supports.
   * Machine numbers are only meaningful within one architecture (for
   * example bfd_mach_aarch64 is 0), so check the architecture first. */
  arch_info = bfd_get_arch_info(bfd_handle);
  binary->architecture_name = std::string(arch_info->printable_name);
  switch(arch_info->arch) {
  case bfd_arch_i386:
    binary->architecture = Binary::ARCH_X86;
    switch(arch_info->mach) {
    case bfd_mach_i386_i386:
      binary->address_width_bits = 32;
      break;
    case bfd_mach_x86_64:
      binary->address_width_bits = 64;
      break;
    default:
      goto unsupported_architecture;
    }
    break;
  case bfd_arch_aarch64:
    binary->architecture = Binary::ARCH_AARCH64;
    switch(arch_info->mach) {
    case bfd_mach_aarch64:
      binary->address_width_bits = 64;
      break;
    case bfd_mach_aarch64_ilp32:
      binary->address_width_bits = 32;
      break;
    default:
      goto unsupported_architecture;
    }
    break;
  default:
  unsupported_architecture:
    fprintf(stderr, "unsupported architecture (%s)\n",
            arch_info->printable_name);
    goto fail;
  }

  /* Symbol handling is best-effort only (they may not even be present).
   * Both passes share one index so a definition in either table overrides
   * a weak definition of the same name, keeping only the latest version. */
  {
    SymbolIndex name_index;
    load_symbols_bfd(bfd_handle, binary, name_index);
    load_dynsym_bfd(bfd_handle, binary, name_index);
  }

  /* Section bytes are required for code/data analysis and cannot be optional. */
  if(load_sections_bfd(bfd_handle, binary) < 0) goto fail;

  result = 0;
  goto cleanup;

fail:
  result = -1;

cleanup:
  if(bfd_handle) bfd_close(bfd_handle);

  return result;
}


/**
 * Load a binary file into a caller-provided Binary structure.
 *
 * @param filename Path to the binary file.
 * @param binary Output structure receiving the loaded binary metadata and data.
 * @param requested_type Requested binary type; supported formats are detected by BFD.
 * @return Zero on success, or -1 on failure.
 */
int
load_binary(std::string &filename, Binary *binary, Binary::BinaryType requested_type)
{
  return load_binary_bfd(filename, binary, requested_type);
}


/**
 * Release memory owned by a previously loaded Binary.
 *
 * This frees section contents but leaves the Binary structure and its
 * metadata vectors intact.
 *
 * @param binary Binary whose loaded section buffers should be released.
 */
void
unload_binary(Binary *binary)
{
  size_t section_index;
  Section *section;

  /* Each section owns its bytes buffer independently. */
  for(section_index = 0; section_index < binary->sections.size(); section_index++) {
    section = &binary->sections[section_index];
    if(section->contents) {
      free(section->contents);
    }
  }
}
