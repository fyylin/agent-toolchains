> [!IMPORTANT]
> This document is a historical design / planning note from earlier phases of the project.
> Tool counts, roadmap phases, and completion claims inside it may no longer match the current repository state.
> For current public-facing status, use `README.md`, `API_REFERENCE.md`, `docs/LLM_AGENT_INTEGRATION.md`, and runtime discovery from `build/Release/tool.exe`.

# File Format Handling Design

## Core Idea

**Structured text editing is a core capability of the toolchain. The long-term goal is not just to edit plain text, but to recognize, understand, and precisely modify structured file formats.**

## Processing Flow

```text
1. Detect the format from extension and content features
2. Parse the structure into an internal representation
3. Expose content-aware query operations
4. Apply precise edits to the target region only
5. Validate the output format
```

## Tool Classes

### 1. Format Detection Tools

```bash
# Detect a file format automatically
tool detect_format path=file.txt
# Returns: {"format": "json", "confidence": 0.95, "encoding": "utf-8"}
```

### 2. Structured Parsing Tools

#### JSON

```bash
# Parse JSON
tool parse_json path=config.json
# Returns the full JSON object

# Query JSON (JSONPath)
tool query_json path=config.json query="$.database.host"
# Returns: {"value": "localhost"}

# Edit JSON
tool edit_json path=config.json path="$.database.port" value=5432
# Updates only the target field while preserving structure and comments when possible
```

#### YAML

```bash
# Parse YAML
tool parse_yaml path=config.yaml

# Query YAML
tool query_yaml path=config.yaml query="database.host"

# Edit YAML
tool edit_yaml path=config.yaml path="database.port" value=5432
```

#### TOML

```bash
# Parse TOML
tool parse_toml path=config.toml

# Edit TOML
tool edit_toml path=config.toml section="database" key="port" value=5432
```

#### XML / HTML

```bash
# Parse XML
tool parse_xml path=data.xml

# Query XML with XPath
tool query_xml path=data.xml xpath="//book[@id='123']/title"

# Edit XML
tool edit_xml path=data.xml xpath="//book[@id='123']/price" value="29.99"

# Query HTML with a CSS selector
tool query_html path=page.html selector="div.content > p"
```

#### CSV

```bash
# Parse CSV
tool parse_csv path=data.csv
# Returns: {"headers": [...], "rows": [...]}

# Query CSV with a SQL-like expression
tool query_csv path=data.csv query="SELECT name, age WHERE age > 30"

# Edit CSV
tool edit_csv path=data.csv row=5 column="age" value=35
```

### 3. Code Understanding Tools

```bash
# Parse code into an AST
tool parse_code path=main.cpp language=cpp
# Returns: {"functions": [...], "classes": [...], "imports": [...]}

# Query code elements
tool query_code path=main.cpp type=function name="process_data"
# Returns the function definition location and content

# Make an AST-based edit
tool edit_code path=main.cpp \
  target="function:process_data" \
  action="rename" \
  new_name="handle_data"

# Find references
tool find_references path=main.cpp symbol="process_data"
```

### 4. Markdown Tools

```bash
# Parse Markdown structure
tool parse_markdown path=README.md
# Returns: {"headings": [...], "code_blocks": [...], "links": [...]}

# Extract a section
tool extract_section path=README.md heading="Installation"

# Edit a section
tool edit_markdown path=README.md \
  heading="Installation" \
  content="Updated installation instructions..."
```

### 5. Binary File Tools

```bash
# Read an image (already supported)
tool read_image path=screenshot.png

# Extract text from a PDF
tool extract_pdf path=document.pdf pages="1-5"

# Read Excel in read-only mode
tool read_excel path=data.xlsx sheet="Sheet1"
```

## Implementation Priorities

### P0 (Core, Immediate)

1. **JSON tools**: `parse_json`, `query_json`, `edit_json`, `validate_json`
2. **YAML tools**: `parse_yaml`, `query_yaml`, `edit_yaml`
3. **Code parsing**: `parse_code` with C++ / Python / JavaScript support

### P1 (Important, Near-Term)

4. **TOML tools**: `parse_toml`, `edit_toml`
5. **XML tools**: `parse_xml`, `query_xml`, `edit_xml`
6. **CSV tools**: `parse_csv`, `query_csv`, `edit_csv`
7. **Markdown tools**: `parse_markdown`, `edit_markdown`

### P2 (Enhancement, Later)

8. **Code editing**: `edit_code` based on ASTs
9. **HTML tools**: `parse_html`, `query_html`
10. **Format detection**: `detect_format`

### P3 (Advanced, Optional)

11. **PDF tools**: `extract_pdf`
12. **Excel tools**: `read_excel`
13. **Notebook tools**: `parse_notebook`, `edit_notebook`

## Technology Choices

### JSON / YAML / TOML

- **JSON**: `nlohmann/json` (already integrated)
- **YAML**: `yaml-cpp`
- **TOML**: `toml11` or `cpptoml`

### XML / HTML

- **XML**: `pugixml` or `tinyxml2`
- **HTML**: `gumbo-parser` plus a CSS selector layer

### CSV

- **CSV**: `fast-cpp-csv-parser` or a small custom parser

### Code Parsing

- **C++**: `libclang` or `tree-sitter`
- **Python**: `tree-sitter-python`
- **JavaScript**: `tree-sitter-javascript`
- **General**: `tree-sitter` is the preferred multi-language choice

### Markdown

- **Markdown**: `cmark` or `md4c`

## Design Principles

1. **Minimal dependencies**: prefer lightweight or header-only libraries where practical
2. **Unified interfaces**: keep naming and parameter patterns consistent across format tools
3. **Clear error handling**: include detailed parse failures and locations
4. **Performance awareness**: support streaming for large files where needed
5. **Format preservation**: keep original formatting, indentation, and comments when editing

## Example Scenarios

### Scenario 1: Update a Config File

```bash
# No need to rewrite the entire file
tool edit_json path=config.json path="$.server.port" value=8080
```

### Scenario 2: Extract Data

```bash
# Query data from a CSV
tool query_csv path=users.csv query="SELECT name, email WHERE age > 25"
```

### Scenario 3: Refactor Code

```bash
# Rename a function and update its references
tool edit_code path=main.cpp target="function:old_name" action="rename" new_name="new_name"
```

### Scenario 4: Update Documentation

```bash
# Modify only one section of the README
tool edit_markdown path=README.md heading="Usage" content="Updated usage instructions..."
```

## Next Steps

1. implement the JSON tool suite (`parse`, `query`, `edit`, `validate`)
2. implement the YAML tool suite
3. integrate `tree-sitter` for code parsing
4. implement Markdown tools
5. add support for other formats incrementally