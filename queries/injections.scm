; Language injection for code blocks with explicit language tag
(code_block_3
  (code_block_lang) @injection.language
  (code_block_content) @injection.content
  (#set! injection.combined))

(code_block_4
  (code_block_lang) @injection.language
  (code_block_content) @injection.content
  (#set! injection.combined))

(code_block_5
  (code_block_lang) @injection.language
  (code_block_content) @injection.content
  (#set! injection.combined))

(code_block_6
  (code_block_lang) @injection.language
  (code_block_content) @injection.content
  (#set! injection.combined))

; Language injection for delimited code with language prefix
(delim_code_1
  (delim_code_start) @injection.language
  (delim_code_content) @injection.content
  (#gsub! @injection.language "<`$" "")
  (#set! injection.combined))

(delim_code_2
  (delim_code_start) @injection.language
  (delim_code_content) @injection.content
  (#gsub! @injection.language "<<`$" "")
  (#set! injection.combined))

(delim_code_3
  (delim_code_start) @injection.language
  (delim_code_content) @injection.content
  (#gsub! @injection.language "<<<`$" "")
  (#set! injection.combined))
