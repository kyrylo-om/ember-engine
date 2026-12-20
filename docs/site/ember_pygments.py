"""Code highlighting of the documentation site: a C++ lexer that also marks function and type
names, and dark and light color styles in the Ember palette."""

from pygments.lexers.c_cpp import CppLexer
from pygments.style import Style
from pygments.token import (
    Comment,
    Error,
    Generic,
    Keyword,
    Name,
    Number,
    Operator,
    Punctuation,
    String,
    Text,
    Whitespace,
)


class EmberCppLexer(CppLexer):
    """The C++ lexer of Pygments, which leaves most names unmarked. This one also marks
    - a name followed by `(` as a function, such as `create` in `world.create()`;
    - a name before `::` as a namespace or class scope, such as `ember` in `ember::Vec2`;
    - a name that starts with a capital letter as a type, such as `World` or `Transform`.
    So calls and types stand out in the listings as they do in an editor."""

    name = "C++"
    aliases = ["cpp", "c++"]

    def get_tokens_unprocessed(self, text, stack=("root",)):
        tokens = list(super().get_tokens_unprocessed(text, stack))
        for index, (position, token, value) in enumerate(tokens):
            if token is Name:
                rest = tokens[index + 1 :]
                following = next((v for _, _, v in rest if v.strip()), "")
                if following.startswith("("):
                    token = Name.Function
                elif following.startswith("::"):
                    token = Name.Namespace
                elif value[:1].isupper():
                    token = Name.Class
            yield position, token, value


class EmberDarkStyle(Style):
    """Colors for the dark theme, on the code background #160f22."""

    name = "ember-dark"
    background_color = "#160f22"
    highlight_color = "#412b6b"
    line_number_color = "#6b5f80"

    styles = {
        Text: "#e6def2",
        Whitespace: "#e6def2",
        Error: "#ff6b6b",
        Comment: "italic #8a7ea3",
        Comment.Preproc: "noitalic #ff8fb1",
        Comment.PreprocFile: "noitalic #c3e88d",
        Keyword: "#c792ea",
        Keyword.Type: "#c792ea",
        Keyword.Constant: "#ff9e64",
        Operator: "#d4c6ea",
        Operator.Word: "#c792ea",
        Punctuation: "#b3a6c9",
        Name: "#e6def2",
        Name.Function: "#ff8a4c",
        Name.Class: "#ffcb6b",
        Name.Namespace: "#a99bc4",
        Name.Builtin: "#ff8a4c",
        Name.Attribute: "#e6def2",
        Name.Tag: "#c792ea",
        Name.Variable: "#e6def2",
        Name.Constant: "#ff9e64",
        String: "#c3e88d",
        String.Escape: "#ff9e64",
        Number: "#ff9e64",
        Generic.Prompt: "bold #f25912",
        Generic.Output: "#a99bc4",
        Generic.Emph: "italic",
        Generic.Strong: "bold",
        Generic.Heading: "bold #ffcb6b",
        Generic.Inserted: "#c3e88d",
        Generic.Deleted: "#ff6b6b",
    }


class EmberLightStyle(Style):
    """Colors for the light theme, on the code background #f7f3fc."""

    name = "ember-light"
    background_color = "#f7f3fc"
    highlight_color = "#ffe3d4"
    line_number_color = "#8a7ea3"

    styles = {
        Text: "#2a2140",
        Whitespace: "#2a2140",
        Error: "#c62828",
        Comment: "italic #7d7294",
        Comment.Preproc: "noitalic #b3245c",
        Comment.PreprocFile: "noitalic #2e7d32",
        Keyword: "#6a3fb5",
        Keyword.Type: "#6a3fb5",
        Keyword.Constant: "#b8400a",
        Operator: "#4a3d5e",
        Operator.Word: "#6a3fb5",
        Punctuation: "#5b4e72",
        Name: "#2a2140",
        Name.Function: "#b8400a",
        Name.Class: "#8a5a00",
        Name.Namespace: "#6b5f80",
        Name.Builtin: "#b8400a",
        Name.Attribute: "#2a2140",
        Name.Tag: "#6a3fb5",
        Name.Variable: "#2a2140",
        Name.Constant: "#b8400a",
        String: "#2e7d32",
        String.Escape: "#b8400a",
        Number: "#b8400a",
        Generic.Prompt: "bold #b8400a",
        Generic.Output: "#6b5f80",
        Generic.Emph: "italic",
        Generic.Strong: "bold",
        Generic.Heading: "bold #8a5a00",
        Generic.Inserted: "#2e7d32",
        Generic.Deleted: "#c62828",
    }
