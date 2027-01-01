/*
 * late all|none
 *
 * The libraries that FreeType opens when a font needs them, libpng and zlib:
 * with `all' they are there, and a font's PNG glyph and a gzip stream are
 * read; with `none' both are an unimplemented feature, as in a FreeType
 * built without them, and the font is opened all the same.
 */

#include <freetype/freetype.h>
#include <freetype/ftgzip.h>

#include <stdio.h>
#include <string.h>


  /* Two pixels: red, and half transparent green. */
  static const unsigned char  png[] =
  {
    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00,
    0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x00, 0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0xF4,
    0x22, 0x7F, 0x8A, 0x00, 0x00, 0x00, 0x0F, 0x49, 0x44, 0x41,
    0x54, 0x78, 0xDA, 0x63, 0xF8, 0xCF, 0xC0, 0xF0, 0x1F, 0x08,
    0x1B, 0x00, 0x10, 0x79, 0x03, 0x7E, 0xC4, 0x18, 0x72, 0x90,
    0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42,
    0x60, 0x82
  };

  /* `hello, font', as gzip has it. */
  static const unsigned char  gz[] =
  {
    0x1F, 0x8B, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x03,
    0xCB, 0x48, 0xCD, 0xC9, 0xC9, 0xD7, 0x51, 0x48, 0xCB, 0xCF,
    0x2B, 0x01, 0x00, 0x6A, 0xCF, 0xCC, 0xB6, 0x0B, 0x00, 0x00,
    0x00
  };


  static unsigned char   font[4096];
  static unsigned char*  p;


  static void
  put16( unsigned int  v )
  {
    *p++ = (unsigned char)( v >> 8 );
    *p++ = (unsigned char)v;
  }


  static void
  put32( unsigned long  v )
  {
    put16( (unsigned int)( v >> 16 ) );
    put16( (unsigned int)v );
  }


  static void
  put_bytes( const void*  bytes,
             size_t       size )
  {
    memcpy( p, bytes, size );
    p += size;
  }


  static void
  zeros( size_t  size )
  {
    memset( p, 0, size );
    p += size;
  }


  /* Begins table number N, and ends the one before. */
  static void
  table( int          n,
         const char*  tag )
  {
    unsigned char*  here = p;


    if ( n > 0 )
    {
      p = font + 12 + 16 * ( n - 1 ) + 12;
      put32( (unsigned long)( here - font ) - ( ( (unsigned long)p[-4] << 24 ) |
                                                ( (unsigned long)p[-3] << 16 ) |
                                                ( (unsigned long)p[-2] << 8  ) |
                                                p[-1]                        ) );
      p = here;
    }

    while ( ( p - font ) % 4 )
      *p++ = 0;
    here = p;

    if ( tag )
    {
      p = font + 12 + 16 * n;
      put_bytes( tag, 4 );
      put32( 0 );
      put32( (unsigned long)( here - font ) );
      p = here;
    }
  }


  /* A font of two glyphs and no outlines, the second of them the picture. */
  /* Returns its size.                                                     */
  static size_t
  make_font( int  sbix )
  {
    int  n = 0;
    int  tables = sbix ? 5 : 6;


    memset( font, 0, sizeof ( font ) );
    p = font;
    put32( 0x00010000UL );
    put16( (unsigned int)tables );
    zeros( 6 + 16 * (size_t)tables );

    if ( !sbix )
    {
      table( n++, "CBDT" );
      put32( 0x00030000UL );
      put_bytes( "\001\002\000\001\002", 5 );  /* height, width, x, y, advance */
      put32( sizeof ( png ) );
      put_bytes( png, sizeof ( png ) );

      table( n++, "CBLC" );
      put32( 0x00030000UL );
      put32( 1 );                              /* strikes                      */
      put32( 56 );                             /* the subtables' array, ...    */
      put32( 24 );                             /* ... their size ...           */
      put32( 1 );                              /* ... and number               */
      put32( 0 );
      put_bytes( "\001\000\002\000\000\000\000\000\000\000\000\000", 12 );
      put_bytes( "\001\000\002\000\000\000\000\000\000\000\000\000", 12 );
      put16( 1 );                              /* first and last glyph         */
      put16( 1 );
      put_bytes( "\020\020\040\001", 4 );      /* ppem, ppem, 32 bits          */
      put16( 1 );                              /* the same of the subtable     */
      put16( 1 );
      put32( 8 );
      put16( 1 );                              /* index format, image format   */
      put16( 17 );
      put32( 4 );                              /* the image in CBDT            */
      put32( 0 );
      put32( 9 + sizeof ( png ) );
    }

    table( n++, "head" );
    put32( 0x00010000UL );
    zeros( 8 );
    put32( 0x5F0F3CF5UL );
    put16( 0 );
    put16( 16 );                               /* units of an em               */
    zeros( 34 );

    table( n++, "hhea" );
    put32( 0x00010000UL );
    put16( 16 );
    zeros( 28 );
    put16( 1 );                                /* metrics in hmtx              */

    table( n++, "hmtx" );
    put16( 16 );
    zeros( 4 );

    table( n++, "maxp" );
    put32( 0x00005000UL );
    put16( 2 );

    if ( sbix )
    {
      table( n++, "sbix" );
      put16( 1 );
      put16( 1 );
      put32( 1 );                              /* strikes                      */
      put32( 12 );
      put16( 16 );                             /* ppem                         */
      put16( 72 );
      put32( 16 );                             /* glyph 0: none                */
      put32( 16 );
      put32( 16 + 8 + sizeof ( png ) );
      put32( 0 );                              /* its origin                   */
      put_bytes( "png ", 4 );
      put_bytes( png, sizeof ( png ) );
    }

    table( n, NULL );
    return (size_t)( p - font );
  }


  static int
  expect( const char*  what,
          int          got,
          int          wanted )
  {
    printf( "%s: error %d, %d expected\n", what, got, wanted );
    return got != wanted;
  }


  int
  main( int     argc,
        char**  argv )
  {
    static const unsigned char  pixels[] = { 0x00, 0x00, 0xFF, 0xFF,
                                             0x00, 0x80, 0x00, 0x80 };

    int            missing, bad = 0, sbix;
    FT_Library     library;
    FT_StreamRec   source, stream;
    unsigned char  text[32];


    if ( argc != 2 || ( strcmp( argv[1], "all" ) && strcmp( argv[1], "none" ) ) )
      return 2;
    missing = strcmp( argv[1], "none" ) ? 0 : FT_Err_Unimplemented_Feature;

    if ( FT_Init_FreeType( &library ) )
      return 2;

    for ( sbix = 0; sbix < 2; sbix++ )
    {
      const char*  name = sbix ? "sbix" : "CBDT";
      size_t       size = make_font( sbix );
      int          twice;
      FT_Face      face;


      if ( expect( name,
                   FT_New_Memory_Face( library, font, (FT_Long)size, 0, &face ), 0 ) )
        return 1;
      bad |= expect( "its size", FT_Select_Size( face, 0 ), 0 );

      for ( twice = 0; twice < 2; twice++ )
      {
        bad |= expect( "its PNG glyph's metrics",
                       FT_Load_Glyph( face, 1, FT_LOAD_COLOR | FT_LOAD_BITMAP_METRICS_ONLY ),
                       missing );
        bad |= expect( "its PNG glyph",
                       FT_Load_Glyph( face, 1, FT_LOAD_COLOR ), missing );
        if ( !missing                                                         &&
             ( face->glyph->bitmap.pixel_mode != FT_PIXEL_MODE_BGRA         ||
               face->glyph->bitmap.width != 2                               ||
               face->glyph->bitmap.rows != 1                                ||
               memcmp( face->glyph->bitmap.buffer, pixels, sizeof ( pixels ) ) ) )
        {
          printf( "its pixels are wrong\n" );
          bad = 1;
        }
      }

      FT_Done_Face( face );
    }

    memset( &source, 0, sizeof ( source ) );
    source.base   = (unsigned char*)gz;
    source.size   = sizeof ( gz );
    source.memory = *(FT_Memory*)library;      /* FT_LibraryRec's first field  */
    if ( expect( "a gzip stream", FT_Stream_OpenGzip( &stream, &source ), missing ) )
      return 1;
    if ( !missing )
    {
      bad |= stream.size != 11 || memcmp( stream.base, "hello, font", 11 );
      stream.close( &stream );
    }

    {
      FT_ULong  size = sizeof ( text );


      bad |= expect( "gzip data",
                     FT_Gzip_Uncompress( source.memory, text, &size, gz, sizeof ( gz ) ),
                     missing );
      bad |= !missing && ( size != 11 || memcmp( text, "hello, font", 11 ) );
    }

    FT_Done_FreeType( library );
    printf( bad ? "FAILED\n" : "passed\n" );

    return bad;
  }


/* END */
