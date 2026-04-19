/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: 'eure',

  externals: $ => [
    // Code block language tag (identifier after opening fence, before first newline)
    $._code_block_lang,
    // Code block content (stops before closing N backticks)
    $._code_block_content_3,
    $._code_block_content_4,
    $._code_block_content_5,
    $._code_block_content_6,
    // Code block end delimiters
    $._code_block_end_3,
    $._code_block_end_4,
    $._code_block_end_5,
    $._code_block_end_6,
    // Delimited literal string content and end markers
    $._delim_str_content,
    $._delim_str_end_1,
    $._delim_str_end_2,
    $._delim_str_end_3,
    // Delimited code content and end markers
    $._delim_code_content,
    $._delim_code_end_1,
    $._delim_code_end_2,
    $._delim_code_end_3,
  ],

  word: $ => $.identifier,

  extras: $ => [
    /\s/,
    $.comment,
    $.block_comment,
  ],

  rules: {
    // source_file = optional headless binding, then bindings, then sections
    source_file: $ => seq(
      optional($._headless_binding),
      repeat($.binding),
      repeat($.section),
    ),

    // Headless binding: bare = value or : text without a key path
    _headless_binding: $ => choice(
      seq('=', $._value),
      seq(':', optional($.text_content)),
    ),

    // Regular binding: key_path followed by value, section block, or text
    binding: $ => seq(
      $.key_path,
      $._binding_rhs,
    ),

    _binding_rhs: $ => choice(
      seq('=', $._value),
      $.section_binding,
      seq(':', optional($.text_content)),
    ),

    // key { document } — inlined document value in binding position
    section_binding: $ => seq(
      '{',
      optional($._block_body),
      '}',
    ),

    text_content: $ => /[^\r\n]+/,

    // @ key_path body
    section: $ => seq(
      '@',
      $.key_path,
      optional($._section_body),
    ),

    // A section body is either a block { ... } or a flat body
    _section_body: $ => choice(
      seq('{', optional($._block_body), '}'),
      $._flat_body,
    ),

    // Flat body: only headless binding + bindings — no nested sections
    // (per eure.par: FlatBody: SectionHead { Binding })
    _flat_body: $ => choice(
      seq($._headless_binding, repeat($.binding)),
      repeat1($.binding),
    ),

    // Block body inside { }: full document — headless binding + bindings + sections
    _block_body: $ => choice(
      seq($._headless_binding, repeat($.binding), repeat($.section)),
      seq(repeat1($.binding), repeat($.section)),
      repeat1($.section),
    ),

    // Key path: segments separated by dots or array markers.
    // prec.right: when seeing '[' after a key segment, prefer extending key_path.
    key_path: $ => prec.right(seq(
      $._first_key_segment,
      repeat($._key_tail),
    )),

    _first_key_segment: $ => choice(
      $.key_segment,
      $.array_marker,
    ),

    _key_tail: $ => choice(
      seq('.', $.key_segment),
      $.array_marker,
    ),

    array_marker: $ => seq('[', optional($.integer), ']'),

    key_segment: $ => choice(
      $.key_identifier,
      $.extension_key,
      $.string,
      $.integer,
      $.float,
      $.key_tuple,
      $.tuple_index,
      $.hole,
    ),

    // true/false/null are valid as key identifiers
    key_identifier: $ => choice(
      $.identifier,
      alias('true', $.identifier),
      alias('false', $.identifier),
      alias('null', $.identifier),
    ),

    extension_key: $ => seq('$', $.identifier),

    tuple_index: $ => seq('#', $.integer),

    // Key tuple: only values usable as map keys
    key_tuple: $ => seq(
      '(',
      optional(seq(
        $._key_value,
        repeat(seq(',', $._key_value)),
        optional(','),
      )),
      ')',
    ),

    _key_value: $ => choice(
      $.integer,
      alias('true', $.boolean),
      alias('false', $.boolean),
      $.string,
      $.key_tuple,
      $.hole,
    ),

    // Values
    _value: $ => choice(
      $.object,
      $.array,
      $.tuple,
      $.number,
      $.boolean,
      $.null,
      $.strings,
      $.hole,
      $.code_block,
      $.inline_code,
    ),

    // Object: { [= value,] [key => value,]* }
    object: $ => seq(
      '{',
      optional(seq(
        seq('=', $._value),
        optional(','),
      )),
      repeat(seq(
        $.key_path,
        '=>',
        $._value,
        optional(','),
      )),
      '}',
    ),

    array: $ => seq(
      '[',
      optional(seq(
        $._value,
        repeat(seq(',', $._value)),
        optional(','),
      )),
      ']',
    ),

    tuple: $ => seq(
      '(',
      optional(seq(
        $._value,
        repeat(seq(',', $._value)),
        optional(','),
      )),
      ')',
    ),

    number: $ => choice($.float, $.integer, $.inf, $.nan),

    boolean: $ => choice('true', 'false'),

    null: $ => 'null',

    hole: $ => /![\p{XID_Start}_]?[\p{XID_Continue}-]*/u,

    // Strings with optional continuation via backslash
    strings: $ => seq($.string, repeat(seq('\\', $.string))),

    string: $ => choice(
      $.escaped_string,
      $.literal_string,
      $.delim_string_1,
      $.delim_string_2,
      $.delim_string_3,
    ),

    escaped_string: $ => /"([^"\\]|\\.)*"/,

    literal_string: $ => /'[^']*'/,

    delim_string_1: $ => seq(
      "<'",
      optional($._delim_str_content),
      $._delim_str_end_1,
    ),
    delim_string_2: $ => seq(
      "<<'",
      optional($._delim_str_content),
      $._delim_str_end_2,
    ),
    delim_string_3: $ => seq(
      "<<<'",
      optional($._delim_str_content),
      $._delim_str_end_3,
    ),

    // Code blocks
    code_block: $ => choice(
      $.code_block_3,
      $.code_block_4,
      $.code_block_5,
      $.code_block_6,
    ),

    code_block_3: $ => seq(
      alias('```', $.code_block_fence),
      optional(alias($._code_block_lang, $.code_block_lang)),
      optional(alias($._code_block_content_3, $.code_block_content)),
      alias($._code_block_end_3, $.code_block_fence),
    ),
    code_block_4: $ => seq(
      alias('````', $.code_block_fence),
      optional(alias($._code_block_lang, $.code_block_lang)),
      optional(alias($._code_block_content_4, $.code_block_content)),
      alias($._code_block_end_4, $.code_block_fence),
    ),
    code_block_5: $ => seq(
      alias('`````', $.code_block_fence),
      optional(alias($._code_block_lang, $.code_block_lang)),
      optional(alias($._code_block_content_5, $.code_block_content)),
      alias($._code_block_end_5, $.code_block_fence),
    ),
    code_block_6: $ => seq(
      alias('``````', $.code_block_fence),
      optional(alias($._code_block_lang, $.code_block_lang)),
      optional(alias($._code_block_content_6, $.code_block_content)),
      alias($._code_block_end_6, $.code_block_fence),
    ),

    // Inline code
    inline_code: $ => choice(
      $.delim_code,
      $.inline_code_simple,
    ),

    inline_code_simple: $ => /[a-zA-Z0-9_-]*`[^`\r\n]*`/,

    delim_code: $ => choice(
      $.delim_code_1,
      $.delim_code_2,
      $.delim_code_3,
    ),

    delim_code_1: $ => seq(
      alias(/[a-zA-Z0-9_-]*<`/, $.delim_code_start),
      optional(alias($._delim_code_content, $.delim_code_content)),
      alias($._delim_code_end_1, $.delim_code_end),
    ),
    delim_code_2: $ => seq(
      alias(/[a-zA-Z0-9_-]*<<`/, $.delim_code_start),
      optional(alias($._delim_code_content, $.delim_code_content)),
      alias($._delim_code_end_2, $.delim_code_end),
    ),
    delim_code_3: $ => seq(
      alias(/[a-zA-Z0-9_-]*<<<`/, $.delim_code_start),
      optional(alias($._delim_code_content, $.delim_code_content)),
      alias($._delim_code_end_3, $.delim_code_end),
    ),

    // Numbers
    integer: $ => token(/[-+]?\d[\d_]*/),
    float: $ => token(
      /[-+]?\d[\d_]*\.\d+([eE][-+]?\d+)?(f32|f64)?|[-+]?\d[\d_]*[eE][-+]?\d+(f32|f64)?/
    ),
    inf: $ => /[-+]?[Ii]nf/,
    nan: $ => /[Nn]a[Nn]/,

    identifier: $ => /[\p{XID_Start}_][\p{XID_Continue}-]*/u,

    comment: $ => token(seq('//', /[^\r\n]*/)),
    block_comment: $ => token(seq('/*', /[^*]*\*+([^/*][^*]*\*+)*/, '/')),
  },
});
