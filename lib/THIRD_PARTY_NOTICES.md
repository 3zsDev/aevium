# Third-party notices

Code in `lib/` that was translated from other projects, with the notices their licences ask to keep.

## runtime/math/functions.av (the exponential, the logarithm, the cube root)

In `lm_expt` and `lm_lnmul` the way an argument is taken apart, the sizes of the tables and the polynomials are those of
ARM's optimized-routines (`math/exp.c`, `pow.c`, `pow_log_data.c`; https://github.com/ARM-software/optimized-routines),
the code of the C libraries glibc and musl, used here under the MIT terms. The same goes for what is made from that file:
runtime/aevium_math.h and the end of runtime/aevium_rt.mjs.

```text
Copyright (c) 2018-2026, Arm Limited.
SPDX-License-Identifier: MIT OR Apache-2.0 WITH LLVM-exception

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

The first guess of `lm_cbrt` (one constant and a polynomial) is that of FreeBSD's `s_cbrt.c`:

```text
Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.

Developed at SunPro, a Sun Microsystems, Inc. business.
Permission to use, copy, modify, and distribute this
software is freely granted, provided that this notice
is preserved.
```

lib/js/jsBuiltins.av's `expm1` and `log1p` (JavaScript's Math.expm1 / Math.log1p) are fdlibm's `s_expm1.c` and `s_log1p.c`,
with the Sun Microsystems notice above them in that file.

## lib/text/bidi.av (Unicode Bidirectional Algorithm)

The tables in the generated part of lib/text/bidi.av (the Bidi_Class of every code point, paired brackets,
mirroring pairs) are derived from the Unicode Character Database 18.0.0 (DerivedBidiClass.txt,
BidiBrackets.txt, BidiMirroring.txt, https://www.unicode.org/Public/UCD/latest/ucd/), by
tools/genBidiData.av.  The algorithm itself is written from the
description in UAX #9, not translated from other code. Unicode data files and software are
distributed under the Unicode License V3:

```text
UNICODE LICENSE V3

COPYRIGHT AND PERMISSION NOTICE

Copyright © 1991-2026 Unicode, Inc.

NOTICE TO USER: Carefully read the following legal agreement. BY
DOWNLOADING, INSTALLING, COPYING OR OTHERWISE USING DATA FILES, AND/OR
SOFTWARE, YOU UNEQUIVOCALLY ACCEPT, AND AGREE TO BE BOUND BY, ALL OF THE
TERMS AND CONDITIONS OF THIS AGREEMENT. IF YOU DO NOT AGREE, DO NOT
DOWNLOAD, INSTALL, COPY, DISTRIBUTE OR USE THE DATA FILES OR SOFTWARE.

Permission is hereby granted, free of charge, to any person obtaining a
copy of data files and any associated documentation (the "Data Files") or
software and any associated documentation (the "Software") to deal in the
Data Files or Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, and/or sell
copies of the Data Files or Software, and to permit persons to whom the
Data Files or Software are furnished to do so, provided that either (a)
this copyright and permission notice appear with all copies of the Data
Files or Software, or (b) this copyright and permission notice appear in
associated Documentation.

THE DATA FILES AND SOFTWARE ARE PROVIDED "AS IS", WITHOUT WARRANTY OF ANY
KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF
THIRD PARTY RIGHTS.

IN NO EVENT SHALL THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE
BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL INDIRECT OR CONSEQUENTIAL DAMAGES,
OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THE DATA
FILES OR SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall
not be used in advertising or otherwise to promote the sale, use or other
dealings in these Data Files or Software without prior written
authorization of the copyright holder.
```

## lib/web/html.av, lib/web/htmlEntities.av (HTML tokenizer)

The states and transitions follow the WHATWG HTML Living Standard, section 13.2.5 (Tokenization). The table of
named character references inside `lib/web/htmlEntities.av` is generated by `tools/genHtmlEntities.av` from
https://html.spec.whatwg.org/entities.json. Copyright WHATWG (Apple, Google, Mozilla, Microsoft); the standard is
licensed under CC BY 4.0, and the parts of it that are incorporated into source code are licensed under the
BSD 3-Clause License (https://github.com/whatwg/html/blob/main/LICENSE).

## lib/web/cssSyntax.av (CSS Syntax Level 3)

The tokenizer and parser follow the algorithms of CSS Syntax Module Level 3 (W3C, https://www.w3.org/TR/css-syntax-3/,
Candidate Recommendation Draft of 1 October 2026). 

## lib/net/publicSuffixData.av (Public Suffix List)

The Public Suffix List is at https://publicsuffix.org/list/public_suffix_list.dat (used here: version 2026-12-08_20-45-04_UTC, commit
46320cb23b6d1c992705ca025e47ff1ec3e2e3a5 of https://github.com/publicsuffix/list). It is a Mozilla project,
licensed under the Mozilla Public License, v. 2.0 (https://mozilla.org/MPL/2.0/). `lib/net/publicSuffixData.av` is generated from it by
`tools/genPublicSuffix.av` (rules turned into ASCII Punycode, grouped in chunks) and stays under the same licence: the source form of the
data is that commit of the list, and this notice and the licence link must stay with it. `lib/net/cookies.av` reads the table.

## lib/net/idna.av (UTS 46 IDNA tables)

The tables between the `BEGIN GENERATED IDNA` and `END GENERATED IDNA` lines of lib/net/idna.av (the UTS 46 status and
mapping of every code point, General_Category Mark, the viramas, and the code points NFC may join to the one before) are
derived from IdnaMappingTable.txt 18.0.0 (https://www.unicode.org/Public/18.0.0/idna/) and UnicodeData.txt of the Unicode
Character Database 18.0.0 by tools/genIdnaData.av.  Unicode License V3, whose full text is in the lib/text/bidi.av section above.

## compiler/name_scripts.av (the scripts of letters)

The table is derived from Scripts.txt and DerivedCoreProperties.txt of the Unicode Character Database 18.0.0 by
tools/genNameScripts.av. Unicode License V3, whose full text is in the lib/text/bidi.av section above.

## lib/js/jsParse.av (JavaScript parser: Unicode identifier tables)

The tables between the `BEGIN GENERATED UNICODE ID` and `END GENERATED UNICODE ID` lines of lib/js/jsParse.av
(ID_Start and ID_Continue) are derived from the Unicode Character Database 18.0.0 (DerivedCoreProperties.txt,
https://www.unicode.org/Public/UCD/latest/ucd/), by tools/genUnicodeId.av. Unicode data files are distributed
under the Unicode License V3, whose full text is in the lib/text/bidi.av section above.
The property-name table for `\p{...}` in regular expressions lists names and aliases from PropertyAliases.txt and
PropertyValueAliases.txt of the same database (same license).


## lib/js/jsRegExp.av (RegExp Unicode properties)

The tables between the `BEGIN GENERATED UNICODE PROPERTIES` and `END GENERATED UNICODE PROPERTIES` lines of lib/js/jsRegExp.av
(General_Category, Script, Script_Extensions, the binary properties of ECMA-262's table and the emoji sequence
properties used by `\p{...}`) are derived from the Unicode Character Database 18.0.0 (DerivedGeneralCategory.txt,
Scripts.txt, ScriptExtensions.txt, PropList.txt, DerivedCoreProperties.txt, DerivedBinaryProperties.txt,
DerivedNormalizationProps.txt, PropertyAliases.txt, PropertyValueAliases.txt, emoji-data.txt, emoji-sequences.txt,
emoji-zwj-sequences.txt) by tools/genUnicodeProps.av. Unicode License V3, whose full text is in the lib/text/bidi.av section above.

## lib/js/jsIntl.av (Intl locale data) and lib/text/unicodeNorm.av (Unicode normalization)

The tables between the `BEGIN GENERATED INTL DATA` and `END GENERATED INTL DATA` lines of lib/js/jsIntl.av (plural rules,
number symbols and patterns, compact and currency names, units, list patterns, relative-time fields, Gregorian calendar
names and patterns, time zone GMT formats, likely subtags, locale aliases and BCP 47 keyword aliases) are derived from
the Unicode Common Locale Data Repository (CLDR) 49.0.0, JSON form from https://github.com/unicode-org/cldr-json, by
tools/genIntlData.av. The tables between the `BEGIN GENERATED UNICODE NORMALIZATION` and `END GENERATED UNICODE
NORMALIZATION` lines of lib/text/unicodeNorm.av (decompositions, combining classes, canonical compositions) are derived from the Unicode Character
Database 18.0.0 (UnicodeData.txt, DerivedNormalizationProps.txt) by tools/genUnicodeNorm.av. CLDR and the Unicode
Character Database are distributed under the Unicode License V3, whose full text is in the lib/text/bidi.av section above.

## lib/graphics/scripts.av (character classes for shaping)

The tables in the generated part of lib/graphics/scripts.av are derived by tools/genScriptData.av from the Unicode Character
Database 18.0.0 (UnicodeData.txt, Scripts.txt, IndicSyllabicCategory.txt, IndicPositionalCategory.txt, CompositionExclusions.txt,
DerivedJoiningType.txt; Unicode License V3, whose full text is in the lib/text/bidi.av section above) and from the data files of
the Universal Shaping Engine's specification (IndicSyllabicCategory-Additional.txt, IndicPositionalCategory-Additional.txt,
IndicShapingInvalidCluster.txt, https://github.com/microsoft/font-tools). The shaping itself is written from the OpenType
specification. The font-tools data files are under the MIT licence:

```text
MIT License

Copyright (c) Microsoft Corporation.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE
```

## lib/data/compress.av (Brotli decoder: static dictionary and tables)

The Brotli static dictionary (`BROTLI_DICTIONARY`, 122784 bytes, stored as Base64 lines), the word transforms
(`BROTLI_TRANSFORMS`) and the context lookup tables (`BROTLI_LUT0` to `BROTLI_LUT2`) in lib/data/compress.av are the data of
RFC 7932 (https://www.rfc-editor.org/rfc/rfc7932), taken from https://github.com/google/brotli and checked against the
CRC-32 values the RFC gives. The decoder itself is written for Aevium from the RFC text. The google/brotli code and data
are under the MIT licence:

```
Copyright (c) 2009, 2010, 2013-2016 by the Brotli Authors.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```
