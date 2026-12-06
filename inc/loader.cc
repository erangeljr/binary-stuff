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
  size_t index;  /* Position of the kept symbol in Binary::symbols. */
  bool   weak;   /* Whether the kept symbol is a weak definition.   */
  bool   undef;  /* Whether the kept symbol is only a reference.    */
};
typedef std::map<std::string, SymbolSlot> SymbolIndex;
 
 
/**
 * Translate libbfd symbol flags into the loader's symbol binding.
 *
 * @param bsym The libbfd symbol.
 * @return The symbol's binding; undefined non-weak references are global.
 */
static Symbol::SymbolBind
symbol_bind(asymbol *bsym)
{
  if(bsym->flags & BSF_WEAK)                      return Symbol::SYM_BIND_WEAK;
  if(bsym->flags & (BSF_GLOBAL | BSF_GNU_UNIQUE)) return Symbol::SYM_BIND_GLOBAL;
  if(bsym->flags & BSF_LOCAL)                     return Symbol::SYM_BIND_LOCAL;
  if(bfd_is_und_section(bsym->section))           return Symbol::SYM_BIND_GLOBAL;
  return Symbol::SYM_BIND_UKN;
}
 
 
/**
 * Classify a libbfd symbol as a function or a data object.
 *
 * @param bsym The libbfd symbol.
 * @param type Receives SYM_TYPE_FUNC or SYM_TYPE_DATA.
 * @return true if the symbol is a function or data object and should be
 *         loaded; false for every other kind (sections, files, etc.).
 */
static bool
symbol_type(asymbol *bsym, Symbol::SymbolType *type)
{
  if(bsym->flags & BSF_FUNCTION) {
    *type = Symbol::SYM_TYPE_FUNC;
    return true;
  }
  if(bsym->flags & BSF_OBJECT) {
    *type = Symbol::SYM_TYPE_DATA;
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
 * @param bin Output structure receiving the symbol.
 * @param bsym The libbfd symbol to add.
 * @param type Whether the symbol is a function or a data object.
 * @param index Name-to-slot map shared across symbol tables.
 */
static void
add_symbol(Binary *bin, asymbol *bsym, Symbol::SymbolType type,
           SymbolIndex &index)
{
  Symbol *sym;
  std::string name(bsym->name);
  bool is_weak    = (bsym->flags & BSF_WEAK) != 0;
  bool is_global  = (bsym->flags & (BSF_GLOBAL | BSF_WEAK | BSF_GNU_UNIQUE)) != 0;
  bool is_undef   = bfd_is_und_section(bsym->section);
  std::string key = name.substr(0, name.find('@'));
  bool indexed    = false;
  SymbolIndex::iterator it;
 
  if(is_global || is_undef) {
    it = index.find(key);
    if(it == index.end()) {
      indexed = true;  /* First sighting: remember this entry below. */
    } else {
      if(is_undef) {
        return;  /* A reference never replaces anything already kept. */
      }
      sym = &bin->symbols[it->second.index];
      if(it->second.weak || it->second.undef) {
        /* Override the weak (or undefined placeholder) symbol in place. */
        sym->type = type;
        sym->bind = symbol_bind(bsym);
        sym->addr = bfd_asymbol_value(bsym);
        it->second.weak  = is_weak;
        it->second.undef = false;
        return;
      }
      /* The kept symbol is strong.  Weak definitions and duplicates of the
       * same symbol are dropped; another version is kept separately. */
      if(is_weak || sym->addr == bfd_asymbol_value(bsym)) {
        return;
      }
    }
  }
 
  bin->symbols.push_back(Symbol());
  sym = &bin->symbols.back();
  sym->type = type;
  sym->bind = symbol_bind(bsym);
  sym->name = name;
  sym->addr = is_undef ? 0 : bfd_asymbol_value(bsym);
 
  if(indexed) {
    SymbolSlot slot;
    slot.index = bin->symbols.size() - 1;
    slot.weak  = is_weak && !is_undef;
    slot.undef = is_undef;
    index[key] = slot;
  }
}
 
 
/**
 * Open a file with libbfd and verify that it contains a supported object
 * format.  The caller owns the returned bfd handle and must close it.
 *
 * @param fname Path to the binary to open.
 * @return An initialized BFD handle, or NULL if the file cannot be opened.
 */
static bfd*
open_bfd(std::string &fname)
{
  static int bfd_inited = 0;
 
  bfd *bfd_h;
 
  /* Initialize libbfd once for the lifetime of this process. */
  if(!bfd_inited) {
    bfd_init();
    bfd_inited = 1;
  }
 
  bfd_h = bfd_openr(fname.c_str(), NULL);
  if(!bfd_h) {
    fprintf(stderr, "failed to open binary '%s' (%s)\n",
            fname.c_str(), bfd_errmsg(bfd_get_error()));
    return NULL;
  }
 
  if(!bfd_check_format(bfd_h, bfd_object)) {
    fprintf(stderr, "file '%s' does not look like an executable (%s)\n",
            fname.c_str(), bfd_errmsg(bfd_get_error()));
    return NULL;
  }
 
  /* Some versions of bfd_check_format pessimistically set a wrong_format
   * error before detecting the format, and then neglect to unset it once
   * the format has been detected. We unset it manually to prevent problems. */
  bfd_set_error(bfd_error_no_error);
 
  if(bfd_get_flavour(bfd_h) == bfd_target_unknown_flavour) {
    fprintf(stderr, "unrecognized format for binary '%s' (%s)\n",
            fname.c_str(), bfd_errmsg(bfd_get_error()));
    return NULL;
  }
 
  return bfd_h;
}
 
 
/**
 * Load function and data symbols from the regular symbol table.
 *
 * Missing or unreadable symbol tables are reported to stderr and result in
 * failure only for this symbol-loading pass.
 *
 * @param bfd_h BFD handle for the binary.
 * @param bin Output structure receiving discovered function and data symbols.
 * @param index Weak-symbol bookkeeping shared with the dynamic pass.
 * @return Zero on success, or -1 if the symbol table cannot be read.
 */
static int
load_symbols_bfd(bfd *bfd_h, Binary *bin, SymbolIndex &index)
{
  int ret;
  long n, nsyms, i;
  asymbol **bfd_symtab;
  Symbol::SymbolType symtype;
 
  bfd_symtab = NULL;
 
  /* This bound includes storage for the symbol table entries themselves. */
  n = bfd_get_symtab_upper_bound(bfd_h);
  if(n < 0) {
    fprintf(stderr, "failed to read symtab (%s)\n",
            bfd_errmsg(bfd_get_error()));
    goto fail;
  } else if(n) {
    bfd_symtab = (asymbol**)malloc(n);
    if(!bfd_symtab) {
      fprintf(stderr, "out of memory\n");
      goto fail;
    }
    /* Canonicalize the table before copying entries into our data model. */
    nsyms = bfd_canonicalize_symtab(bfd_h, bfd_symtab);
    if(nsyms < 0) {
      fprintf(stderr, "failed to read symtab (%s)\n",
              bfd_errmsg(bfd_get_error()));
      goto fail;
    }
    /* Keep functions and data objects, both local and global. */
    for(i = 0; i < nsyms; i++) {
      if(symbol_type(bfd_symtab[i], &symtype)) {
        add_symbol(bin, bfd_symtab[i], symtype, index);
      }
    }
  }
 
  ret = 0;
  goto cleanup;
 
fail:
  ret = -1;
 
cleanup:
  if(bfd_symtab) free(bfd_symtab);
 
  return ret;
}
 
 
/**
 * Load function and data symbols from the dynamic symbol table.
 *
 * Dynamic symbols are useful for binaries whose normal symbol table is
 * stripped or absent.
 *
 * @param bfd_h BFD handle for the binary.
 * @param bin Output structure receiving discovered function and data symbols.
 * @param index Weak-symbol bookkeeping shared with the static pass.
 * @return Zero on success, or -1 if the dynamic symbol table cannot be read.
 */
static int
load_dynsym_bfd(bfd *bfd_h, Binary *bin, SymbolIndex &index)
{
  int ret;
  long n, nsyms, i;
  asymbol **bfd_dynsym;
  Symbol::SymbolType symtype;
 
  bfd_dynsym = NULL;
 
  /* Query first so that a missing dynamic table can be distinguished from
   * an allocation-sized table. */
  n = bfd_get_dynamic_symtab_upper_bound(bfd_h);
  if(n < 0) {
    fprintf(stderr, "failed to read dynamic symtab (%s)\n",
            bfd_errmsg(bfd_get_error()));
    goto fail;
  } else if(n) {
    bfd_dynsym = (asymbol**)malloc(n);
    if(!bfd_dynsym) {
      fprintf(stderr, "out of memory\n");
      goto fail;
    }
    /* Convert dynamic symbols into the loader's stable Symbol representation. */
    nsyms = bfd_canonicalize_dynamic_symtab(bfd_h, bfd_dynsym);
    if(nsyms < 0) {
      fprintf(stderr, "failed to read dynamic symtab (%s)\n",
              bfd_errmsg(bfd_get_error()));
      goto fail;
    }
    /* Filter dynamic entries to retain only functions and data objects. */
    for(i = 0; i < nsyms; i++) {
      if(symbol_type(bfd_dynsym[i], &symtype)) {
        add_symbol(bin, bfd_dynsym[i], symtype, index);
      }
    }
  }
 
  ret = 0;
  goto cleanup;
 
fail:
  ret = -1;
 
cleanup:
  if(bfd_dynsym) free(bfd_dynsym);
 
  return ret;
}
 
 
/**
 * Copy all code and data sections from a BFD object into a Binary structure.
 *
 * Sections of other types are ignored.  On allocation or read failure, the
 * partially populated binary must be released by its caller.
 *
 * @param bfd_h BFD handle for the binary.
 * @param bin Output structure receiving section data.
 * @return Zero on success, or -1 if a section cannot be allocated or read.
 */
static int
load_sections_bfd(bfd *bfd_h, Binary *bin)
{
  int bfd_flags;
  uint64_t vma, size;
  const char *secname;
  asection* bfd_sec;
  Section *sec;
  Section::SectionType sectype;
 
  /* libbfd exposes sections as a linked list in the binary's section table. */
  for(bfd_sec = bfd_h->sections; bfd_sec; bfd_sec = bfd_sec->next) {
    bfd_flags = bfd_section_flags(bfd_sec);
 
    sectype = Section::SEC_TYPE_NONE;
    if(bfd_flags & SEC_CODE) {
      sectype = Section::SEC_TYPE_CODE;
    } else if(bfd_flags & SEC_DATA) {
      sectype = Section::SEC_TYPE_DATA;
    } else {
      continue;
    }
 
    vma     = bfd_section_vma(bfd_sec);
    size    = bfd_section_size(bfd_sec);
    secname = bfd_section_name(bfd_sec);
    if(!secname) secname = "<unnamed>";
 
    bin->sections.push_back(Section());
    sec = &bin->sections.back();
 
    sec->binary = bin;
    sec->name   = std::string(secname);
    sec->type   = sectype;
    sec->vma    = vma;
    sec->size   = size;
    sec->bytes  = (uint8_t*)malloc(size);
    if(!sec->bytes) {
      fprintf(stderr, "out of memory\n");
      return -1;
    }
 
    /* Copy raw section contents so it remains usable after BFD is closed. */
    if(!bfd_get_section_contents(bfd_h, bfd_sec, sec->bytes, 0, size)) {
      fprintf(stderr, "failed to read section '%s' (%s)\n",
              secname, bfd_errmsg(bfd_get_error()));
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
 * @param fname Path to the binary file.
 * @param bin Output structure receiving the loaded binary metadata and data.
 * @param type Requested binary type hint (currently handled through BFD).
 * @return Zero on success, or -1 if the binary cannot be loaded or is unsupported.
 */
static int
load_binary_bfd(std::string &fname, Binary *bin, Binary::BinaryType type)
{
  int ret;
  bfd *bfd_h;
  const bfd_arch_info_type *bfd_info;
 
  bfd_h = NULL;
 
  bfd_h = open_bfd(fname);
  if(!bfd_h) {
    goto fail;
  }
 
  /* Preserve both the original filename and the entry point reported by BFD. */
  bin->filename = std::string(fname);
  bin->entry    = bfd_get_start_address(bfd_h);
 
  /* Record the on-disk format and normalize the supported flavors. */
  bin->type_str = std::string(bfd_h->xvec->name);
  switch(bfd_h->xvec->flavour) {
  case bfd_target_elf_flavour:
    bin->type = Binary::BIN_TYPE_ELF;
    break;
  case bfd_target_coff_flavour:
    bin->type = Binary::BIN_TYPE_PE;
    break;
  case bfd_target_unknown_flavour:
  default:
    fprintf(stderr, "unsupported binary type (%s)\n", bfd_h->xvec->name);
    goto fail;
  }
 
  /* Normalize architecture metadata to the loader's limited x86 model. */
  bfd_info = bfd_get_arch_info(bfd_h);
  bin->arch_str = std::string(bfd_info->printable_name);
  switch(bfd_info->mach) {
  case bfd_mach_i386_i386:
    bin->arch = Binary::ARCH_X86; 
    bin->bits = 32;
    break;
  case bfd_mach_x86_64:
    bin->arch = Binary::ARCH_X86;
    bin->bits = 64;
    break;
  default:
    fprintf(stderr, "unsupported architecture (%s)\n",
            bfd_info->printable_name);
    goto fail;
  }
 
  /* Symbol handling is best-effort only (they may not even be present).
   * Both passes share one index so a definition in either table overrides
   * a weak definition of the same name, keeping only the latest version. */
  {
    SymbolIndex symindex;
    load_symbols_bfd(bfd_h, bin, symindex);
    load_dynsym_bfd(bfd_h, bin, symindex);
  }
 
  /* Section bytes are required for code/data analysis and cannot be optional. */
  if(load_sections_bfd(bfd_h, bin) < 0) goto fail;
 
  ret = 0;
  goto cleanup;
 
fail:
  ret = -1;
 
cleanup:
  if(bfd_h) bfd_close(bfd_h);
 
  return ret;
}
 
 
/**
 * Load a binary file into a caller-provided Binary structure.
 *
 * @param fname Path to the binary file.
 * @param bin Output structure receiving the loaded binary metadata and data.
 * @param type Requested binary type; supported formats are detected by BFD.
 * @return Zero on success, or -1 on failure.
 */
int
load_binary(std::string &fname, Binary *bin, Binary::BinaryType type)
{
  return load_binary_bfd(fname, bin, type);
}
 
 
/**
 * Release memory owned by a previously loaded Binary.
 *
 * This frees section contents but leaves the Binary structure and its
 * metadata vectors intact.
 *
 * @param bin Binary whose loaded section buffers should be released.
 */
void
unload_binary(Binary *bin)
{
  size_t i;
  Section *sec;
 
  /* Each section owns its bytes buffer independently. */
  for(i = 0; i < bin->sections.size(); i++) {
    sec = &bin->sections[i];
    if(sec->bytes) {
      free(sec->bytes);
    }
  }
}
 
 