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
    SYM_TYPE_UNKNOWN  = 0,
    SYM_TYPE_FUNCTION = 1,  /**< Function (BSF_FUNCTION, ELF STT_FUNC).    */
    SYM_TYPE_DATA     = 2   /**< Data object (BSF_OBJECT, ELF STT_OBJECT). */
  };

  /** Symbol binding (scope), from BSF_LOCAL, BSF_GLOBAL and BSF_WEAK. */
  enum SymbolBind {
    SYM_BIND_UNKNOWN = 0,
    SYM_BIND_LOCAL   = 1,
    SYM_BIND_GLOBAL  = 2,
    SYM_BIND_WEAK    = 3
  };

  /** Initialize a symbol with unknown type and binding and no address. */
  Symbol() : symbol_type(SYM_TYPE_UNKNOWN), binding(SYM_BIND_UNKNOWN),
             name(), address(0) {}

  SymbolType  symbol_type;  /**< Function or data object.                    */
  SymbolBind  binding;      /**< Local, global, or weak scope.               */
  std::string name;         /**< Symbol name, possibly with an @VERSION tag. */
  uint64_t    address;      /**< Virtual address; 0 for undefined imports.   */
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
  Section() : owning_binary(NULL), section_type(SEC_TYPE_NONE),
              virtual_address(0), size_in_bytes(0), contents(NULL) {}

  /**
   * Determine whether a virtual address falls within this section.
   *
   * @param address Virtual address to test.
   * @return true when address is covered by
   *         [virtual_address, virtual_address + size_in_bytes).
   */
  bool contains (uint64_t address) {
    /* Subtracting the base first avoids accepting addresses that wrap around. */
    return (address >= virtual_address) &&
           (address - virtual_address < size_in_bytes);
  }

  Binary       *owning_binary;    /**< Binary that owns this section.         */
  std::string   name;             /**< Section name, e.g. ".text".            */
  SectionType   section_type;     /**< Code or data.                          */
  uint64_t      virtual_address;  /**< Load address (VMA) of the first byte.  */
  uint64_t      size_in_bytes;    /**< Number of bytes in contents.           */
  uint8_t      *contents;         /**< Raw section bytes, owned by the section. */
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
    ARCH_NONE    = 0,
    ARCH_X86     = 1,  /**< 32-bit i386 or 64-bit x86-64.          */
    ARCH_AARCH64 = 2   /**< 64-bit ARM (AArch64), or its ILP32 ABI. */
  };

  /** Initialize a binary with no detected format, architecture, or entry point. */
  Binary() : binary_type(BIN_TYPE_AUTO), architecture(ARCH_NONE),
             address_width_bits(0), entry_point_address(0) {}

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

  std::string          filename;             /**< Path the binary was loaded from.  */
  BinaryType           binary_type;          /**< ELF or PE.                        */
  std::string          binary_type_name;     /**< BFD target name, e.g. elf64-x86-64. */
  BinaryArch           architecture;         /**< Instruction-set architecture.     */
  std::string          architecture_name;    /**< BFD name, e.g. i386:x86-64.       */
  unsigned             address_width_bits;   /**< 32 or 64.                         */
  uint64_t             entry_point_address;  /**< Address execution starts at.     */
  std::vector<Section> sections;             /**< Loaded code and data sections.    */
  std::vector<Symbol>  symbols;              /**< Loaded function and data symbols. */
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
