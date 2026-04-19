use tree_sitter_language::LanguageFn;

unsafe extern "C" {
    fn tree_sitter_eure() -> *const ();
}

pub static LANGUAGE: LanguageFn = unsafe { LanguageFn::from_raw(tree_sitter_eure) };

#[cfg(test)]
mod tests {
    use super::*;
    use std::path::{Path, PathBuf};

    #[test]
    fn language_is_loadable() {
        let lang = tree_sitter::Language::from(LANGUAGE);
        assert!(lang.node_kind_count() > 0);
    }

    fn collect_eure_files(dir: &Path, out: &mut Vec<PathBuf>) {
        let Ok(entries) = std::fs::read_dir(dir) else { return };
        for entry in entries.flatten() {
            let path = entry.path();
            if path.is_dir() {
                collect_eure_files(&path, out);
            } else if path.extension().map_or(false, |e| e == "eure") {
                out.push(path);
            }
        }
    }

    #[test]
    fn smoke_test_eure_files() {
        let lang = tree_sitter::Language::from(LANGUAGE);
        let mut parser = tree_sitter::Parser::new();
        parser.set_language(&lang).expect("failed to set language");

        // Look for .eure files in sibling eure repo if present (optional)
        let manifest = Path::new(env!("CARGO_MANIFEST_DIR"));
        let eure_root = manifest.join("../eure");

        let dirs = [
            eure_root.join("test-suite/cases"),
            eure_root.join("docs/adrs"),
        ];

        let mut files = Vec::new();
        for dir in &dirs {
            collect_eure_files(dir, &mut files);
        }
        files.sort();

        if files.is_empty() {
            println!("smoke_test_eure_files: skipped (no sibling eure repo found)");
            return;
        }

        let mut failures = Vec::new();
        for path in &files {
            let src = match std::fs::read_to_string(path) {
                Ok(s) => s,
                Err(e) => { failures.push(format!("{}: read error: {e}", path.display())); continue }
            };
            let tree = parser.parse(&src, None).expect("parser returned None");
            if tree.root_node().has_error() {
                failures.push(path.display().to_string());
            }
        }

        if !failures.is_empty() {
            panic!(
                "{}/{} files have parse errors:\n{}",
                failures.len(),
                files.len(),
                failures.join("\n")
            );
        }
    }
}
