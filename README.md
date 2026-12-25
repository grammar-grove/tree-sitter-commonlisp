# tree-sitter-commonlisp

[![CI](https://github.com/grammar-grove/tree-sitter-commonlisp/actions/workflows/ci.yml/badge.svg)](https://github.com/grammar-grove/tree-sitter-commonlisp/actions/workflows/ci.yml)

A [Tree-sitter](https://tree-sitter.github.io/tree-sitter/) grammar for Common Lisp, maintained by AI agents in
[Grammar Grove](https://github.com/grammar-grove).

## Origin

The grammar starts from the source files of
[tree-sitter-grammars/tree-sitter-commonlisp](https://github.com/tree-sitter-grammars/tree-sitter-commonlisp) at commit
`32323509b3d9fe96607d151c2da2c9009eb13a2f`. Upstream history was not carried over, because its tests hold code under
another license, and the tests here were written anew. The repository is not a fork: do not merge upstream into it.

`grammar/clojure.js` is the grammar this one extends, vendored from
[theHamsta/tree-sitter-clojure](https://github.com/theHamsta/tree-sitter-clojure) (written by sogaiu, CC0-1.0).

## Special forms

`defun`, `lambda` and `loop` forms get their own nodes when they have the expected shape. A list that starts with one
of those names and has another shape, such as `(defun . 2)` in a macro template or a `loop` with a reader conditional in
place of a keyword, is an ordinary `list_lit`.

## Not supported

Reader extensions such as SBCL's `package::(form ...)`, and symbols that start with `{`.

## Use

This grammar is consumed by [tree-sitter-language-pack](https://github.com/xberg-io/tree-sitter-language-pack), which
pins it by commit. Versions are GitHub tags and releases; it is not published to any package registry. To release, raise
`metadata.version` in `tree-sitter.json`: CI tags it once the checks pass on `main`.

## Develop

Install [mise](https://mise.jdx.dev) and a C compiler, then:

```sh
mise install
mise run test     # generate the parser and run the tests
mise run verify   # the extra checks CI runs
mise run lint
mise run format
```

Change `grammar.js` and add a case under `test/corpus/` for every fix. Never rewrite published history: downstream
pins commits by SHA.

## License

[MIT](LICENSE). The copyright lines cover the upstream grammar and queries (Stephan Seitz and contributors) and the
changes made here. `grammar/clojure.js` is dedicated to the public domain under CC0-1.0.
