/****************************************************************************
 *
 * ftdlnote.h
 *
 *   The note about a library that FreeType opens when a font needs it
 *   (specification only).
 *
 * This file is part of the FreeType project, and may only be used,
 * modified, and distributed under the terms of the FreeType project
 * license, LICENSE.TXT.  By continuing to use, modify, or distribute
 * this file you indicate that you have read the license and
 * understand and accept it fully.
 *
 */


#ifndef FTDLNOTE_H_
#define FTDLNOTE_H_


#include <freetype/fttypes.h>


  /*
   * Such a library is no `DT_NEEDED` entry; the UAPI Group's ELF dlopen
   * metadata, a `.note.dlopen` section, tells it to who packages FreeType.
   */
#define FT_DLOPEN_JSON( feature, description, soname )                  \
          "[{\"feature\":\"" feature "\","                                \
          "\"description\":\"" description "\","                          \
          "\"priority\":\"recommended\",\"soname\":[\"" soname "\"]}]"

#define FT_DLOPEN_NOTE( name, feature, description, soname )            \
  __attribute__(( used, aligned( 4 ), section( ".note.dlopen" ) ))      \
  static const struct                                                   \
  {                                                                     \
    FT_UInt32  namesz, descsz, type;                                    \
    char       owner[4];                                                \
    char       desc[sizeof ( FT_DLOPEN_JSON( feature,                   \
                                             description,               \
                                             soname ) )];               \
                                                                        \
  } name =                                                              \
  {                                                                     \
    4,                                                                  \
    sizeof ( FT_DLOPEN_JSON( feature, description, soname ) ),          \
    0x407C0C0AU,                                                        \
    "FDO",                                                              \
    FT_DLOPEN_JSON( feature, description, soname )                      \
  }


#endif /* FTDLNOTE_H_ */


/* END */
