fn main() {
    let src_dir = std::path::Path::new("src");

    let mut build = cc::Build::new();
    build.std("c11").include(src_dir);

    build.file(src_dir.join("parser.c"));
    build.file(src_dir.join("scanner.c"));

    build.compile("tree-sitter-eure");
}
