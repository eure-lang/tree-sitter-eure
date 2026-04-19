; Comments
(comment) @comment
(block_comment) @comment.block

; Sections: @ keyword and section name
(section "@" @keyword.operator)
(section (key_path (key_segment (key_identifier (identifier) @label))))

; Extension keys: $ prefix and name
(extension_key "$" @punctuation.special)
(extension_key (identifier) @tag)

; Binding keys (property names)
(binding (key_path (key_segment (key_identifier (identifier) @property))))
(binding (key_path (key_segment (key_identifier) @property)))

; Map bind operator
"=>" @operator

; Assignment operator
"=" @operator

; Text colon
":" @operator

; Strings
(escaped_string) @string
(literal_string) @string
(delim_string_1) @string
(delim_string_2) @string
(delim_string_3) @string

; Numbers
(integer) @number
(float) @number
(inf) @number
(nan) @number

; Booleans and null
(boolean) @boolean
(null) @constant.builtin

; Holes (placeholders)
(hole) @variable.special

; Inline code
(inline_code_simple) @string.special.inline_code
(delim_code_start) @string.special.inline_code
(delim_code_content) @embedded
(delim_code_end) @string.special.inline_code

; Code blocks
(code_block_fence) @punctuation.delimiter
(code_block_lang) @string.special
(code_block_content) @embedded

; Array markers
(array_marker "[" @punctuation.bracket)
(array_marker "]" @punctuation.bracket)
(array_marker (integer) @number)

; Tuple index (#N)
(tuple_index "#" @punctuation.special)
(tuple_index (integer) @number)

; Brackets
["[" "]"] @punctuation.bracket
["(" ")"] @punctuation.bracket
["{" "}"] @punctuation.bracket

; Punctuation
["," "."] @punctuation.delimiter

; String continuation
"\\" @operator

; Section body open/close
(section_binding "{" @punctuation.bracket)
(section_binding "}" @punctuation.bracket)
