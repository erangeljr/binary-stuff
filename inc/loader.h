#ifndef LOADER_H
#define LOADER_H

#include <stdint.h>
#include <string>
#include <vector>

class Binary;
class Section;
class Symbol;

/** Represents a named function or data symbol discovered in a binary. */
class Symbol {
public:
  /** Kinds of symbols supported by the loader. */
  enum SymbolType {
    SYM_TYPE_UKN  = 0,
    SYM_TYPE_FUNC = 1,  /**< Function (BSF_FUNCTION, ELF STT_FUNC).    */
    SYM_TYPE_DATA = 2   /**< Data object (BSF_OBJECT, ELF STT_OBJECT). */
  };

  /** Symbol binding (scope), from BSF_LOCAL, BSF_GLOBAL and BSF_WEAK. */
  enum SymbolBind {
    SYM_BIND_UKN    = 0,
    SYM_BIND_LOCAL  = 1,
    SYM_BIND_GLOBAL = 2,
    SYM_BIND_WEAK   = 3
  };

  /** Initialize a symbol with unknown type and binding and no address. */
  Symbol() : type(SYM_TYPE_UKN), bind(SYM_BIND_UKN), name(), addr(0) {}

  SymbolType  type;
  SymbolBind  bind;
  std::string name;
  uint64_t    addr;
};

/** Represents one code or data section loaded from a binary. */
class Section {
public:
  /** Kinds of sections supported by the loader. */
  enum SectionType {
    SEC_TYPE_NONE = 0,
    SEC_TYPE_CODE = 1,
    SEC_TYPE_DATA = 2
  };

  /** Initialize a section with no owning binary or allocated contents. */
  Section() : binary(NULL), type(SEC_TYPE_NONE), vma(0), size(0), bytes(NULL) {}

  /**
   * Determine whether a virtual address falls within this section.
   *
   * @param address Virtual address to test.
   * @return true when address is covered by [vma, vma + size).
   */
  bool contains (uint64_t address) {
    /* Subtracting vma first avoids accepting addresses that wrap around. */
    return (address >= vma) && (address-vma < size);
  }

  Binary       *binary;  /**< Binary that owns this section. */
  std::string   name;
  SectionType   type;
  uint64_t      vma;
  uint64_t      size;
  uint8_t       *bytes;
};

/** Stores normalized metadata and content loaded from a binary. */
class Binary {
public:
  /** Supported source binary formats. */
  enum BinaryType {
    BIN_TYPE_AUTO = 0,
    BIN_TYPE_ELF  = 1,
    BIN_TYPE_PE   = 2
  };
  /** Supported instruction-set architectures. */
  enum BinaryArch {
    ARCH_NONE = 0,
    ARCH_X86  = 1
  };

  /** Initialize a binary with no detected format, architecture, or entry point. */
  Binary() : type(BIN_TYPE_AUTO), arch(ARCH_NONE), bits(0), entry(0) {}

  /**
   * Find the conventional executable text section.
   *
   * @return Pointer to the .text section, or NULL when it is not present.
   */
  Section *get_text_section() {
    /* BFD section names are stable for the ELF and PE conventions used here. */
    for(auto &section : sections) {
      if(section.name == ".text") return &section;
    }
    return NULL;
  }

  std::string          filename;
  BinaryType           type;
  std::string          type_str;
  BinaryArch           arch;
  std::string          arch_str;
  unsigned             bits;
  uint64_t             entry;
  std::vector<Section> sections;
  std::vector<Symbol>  symbols;
};

/**
 * Load a binary file and populate a caller-provided Binary structure.
 *
 * @param filename Path to the binary file.
 * @param binary Structure receiving metadata, sections, and symbols.
 * @param requested_type Requested format hint; automatic detection is used when supported.
 * @return Zero on success, or a negative value on failure.
 */
int load_binary(std::string &filename, Binary *binary, Binary::BinaryType requested_type);

/**
 * Free section memory owned by a loaded Binary structure.
 *
 * @param binary Binary whose section buffers should be released.
 */
void unload_binary (Binary *binary);

#endif /* LOADER_H */