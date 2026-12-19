# Cpp-OI-Algo-Templates

A collection of C++ algorithm templates for Olympiad in Informatics (OI) and competitive programming. The repository is intended to grow gradually: templates should be easy to copy, combine, and extend.

## Goals

- Provide concise, readable, and reusable implementations of common algorithms and data structures.
- Prioritize correctness, applicability, and implementation clarity over attempting to cover every possible problem type.
- Keep naming and coding conventions consistent enough for quick use during practice and contests.
- Expand the collection incrementally without maintaining a fixed file list in the documentation.

Templates are mainly written for C++26, although some also support older C++ standards. Language requirements that matter to a template should be documented near that template.

## Repository Organization

The README does not maintain a fixed inventory of files or categories, because the collection may grow and reorganize over time. New templates should follow these principles:

- Keep one `.cpp` file focused on one algorithm, data structure, or a closely related group of utilities.
- Place template-specific usage notes near the implementation or public interface.
- Document template parameters, index conventions, numerical limits, and complexity.
- Clearly state boundary conditions, specializations, and assumptions that affect use.
- Prefer a general implementation, while optional problem-specific variants may remain separate or in comments.

Existing content can be discovered from file names, source comments, and directories. The README should describe the project rather than duplicate a changing file catalog.

## Getting Started

### Requirements

A recent GCC/G++ toolchain is recommended, along with:

- GNU C++ extensions
- Git
- AStyle, for optional local formatting

Check the compiler version:

```bash
g++ --version
```

Templates may use standard headers, `<bits/stdc++.h>`, or GNU-specific headers such as `<bits/extc++.h>`. If a template relies on non-standard extensions or a newer language feature, document that dependency in the source.

### Clone the Repository

```bash
git clone https://github.com/wangzhaohan2910/Cpp-OI-Algo-Templates.git
cd Cpp-OI-Algo-Templates
```

Browse or copy individual templates as needed, and include or merge the implementations into your own contest solution.

### Using a Template

There are two common approaches:

1. Copy the implementation into a submitted solution.
2. Include the template file from a local solution.

For a template that contains only declarations or definitions, local usage may look like:

```cpp
#include "template-filename.cpp"
```

Always verify that the target judge or contest environment supports the required compiler mode and headers. In competitive submissions, avoid relying on local files that are not present in the submitted source.

A shared entry file may be used as a starting point for a solution, but it is not required to depend on every template in the repository.

## Template Conventions

### Code Style

- Use descriptive names and prefer clarity over cleverness.
- Use 4-space indentation.
- Follow the existing Allman-style brace layout unless the implementation has an established alternative.
- Keep spacing around operators, pointers, and references consistent.
- Avoid unnecessary abbreviations unless they are standard algorithm terminology.
- Avoid unrelated global state.
- Prefer compile-time constants for values known at compile time.
- Add concise comments for public interfaces and non-obvious operations.

The repository configuration for formatting is stored in the root. Before submitting changes, format the source locally or let the CI workflow apply the configured style.

### Interface Design

Templates should make these properties clear:

- How objects are constructed.
- Whether indices are 0-based or 1-based.
- Which operations mutate state and which only query it.
- Numerical limits and overflow risks.
- Valid ranges and invalid input behavior.
- Whether a type parameter or specialization is required.
- Any required initial state or pre-processing step.

Interface names do not need to be identical across unrelated algorithms. Use the most natural API for the implementation while keeping calls predictable and easy to debug.

### Complexity

Each template should document relevant complexity, where applicable:

- Pre-processing or construction time.
- Time complexity for one update, query, insertion, or deletion.
- Auxiliary space or container storage requirements.
- Whether a bound is worst-case, amortized, or expected.
- Any dependency on randomization, hashing, or machine word size.

## Local Validation

The repository uses GCC for syntax checks and AStyle for formatting.

### Formatting

If AStyle is installed, format C++ sources from the repository root:

```bash
astyle "*.cpp"
```

Formatting rules come from the repository configuration. Because CI discovers source files dynamically, adding or renaming a `.cpp` file should not require updating the README.

### Syntax Checks

A template with no external dependencies can usually be checked with:

```bash
g++ -std=c++26 -Wall -Wextra -fsyntax-only template-filename.cpp
```

If a template depends on types or macros from a shared entry file, include that file during the syntax check:

```bash
g++ -std=c++26 -Wall -Wextra -include entry-filename.cpp -fsyntax-only template-filename.cpp
```

Replace the placeholder names with the entry and template files used in the local solution.

## Continuous Integration

The workflow runs when `.cpp` files or formatting configuration change. It performs the following tasks:

- Formats C++ sources with AStyle.
- Checks syntax using GCC with C++26.
- Uses `-Wall` and `-Wextra` to expose warnings.
- Converts compiler diagnostics into workflow annotations.

The CI check discovers the C++ files in the repository automatically. It does not require each template filename to be listed in configuration or documentation.

## Adding a Template

Recommended workflow:

1. Confirm that an equivalent implementation does not already exist.
2. Choose precise names that do not conflict with common standard-library APIs.
3. Implement the minimal general-purpose version first.
4. Document the intended use, index conventions, constraints, and complexity.
5. Validate typical cases, boundary cases, and small randomized datasets.
6. Run formatting and syntax checks.
7. Keep each change focused and avoid unrelated edits.

Example commit messages:

```text
feat: add <template name>
fix: correct <template name> <problem description>
docs: update template documentation
style: format C++ templates
test: add <template name> verification
```

The text inside angle brackets is descriptive content to replace and is not a fixed filename convention.

## Usage Tips

- Compile locally before a contest and verify the judge's compiler and language mode.
- Check index conventions, numeric ranges, modulo rules, and integer types before copying a template.
- Use `-Wall -Wextra` to detect unused variables, conversions, uninitialized values, and likely boundary errors.
- Test more than maximum-size inputs: include empty data, one-element cases, and boundary intervals.
- Keep the most stable and easiest-to-debug implementation as the default.
- Compare randomized test results against a brute-force implementation to catch off-by-one, lazy-tag, and overflow issues.

## License

This project is released under CC0 1.0 Universal. The source may be used, modified, copied, and redistributed freely. See `LICENSE` for details.
