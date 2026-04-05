# V+ Language Extension for VSCode

Syntax highlighting, code snippets, and IntelliSense for the V+ programming language.

## Features

### 🎨 Syntax Highlighting
- Full syntax highlighting for V+ language
- Support for all keywords, types, and operators
- Highlighting for built-in libraries (time, io, vui)

### 📝 Code Snippets (100+)
- **Language basics**: func, if, while, for, match, class, struct
- **Time library**: time(), timeMs(), sleep(), year(), month(), day()
- **IO library**: input(), readFile(), writeFile(), appendFile()
- **VUI library**: vuiWindow(), vuiButton(), vuiLabel(), vuiInput()
- **Templates**: Complete app templates for quick start

### 🚀 Quick Start

Type these prefixes and press Tab:

```vplus
func        → Function template
if          → If statement
for         → For loop
use time    → Import time library
use io      → Import IO library
use vui     → Import VUI library
use args    → Import args library
vuiapp      → Complete VUI application
benchmark   → Code timing template
argsparse   → Command-line argument parsing
```

## Installation

### Method 1: Automatic (Recommended)
1. Run `install_vscode_ext.bat` from the V+ folder
2. Restart VSCode
3. Open any `.vp` file

### Method 2: Manual
1. Copy `vplus-ext` folder to `%USERPROFILE%\.vscode\extensions\vplus-language-2.0.0`
2. Restart VSCode

## Usage Examples

### Time Library
```vplus
use time;

int start = timeMs();
// Your code here
int end = timeMs();
print("Elapsed: " + (end - start) + "ms");
```

### IO Library
```vplus
use io;

str name = input("Enter your name: ");
print("Hello, " + name + "!");

writeFile("output.txt", "Hello from V+!");
```

### Args Library
```vplus
use args;

if (argsCount() < 1) {
    print("Usage: program <name>");
    give 1;
}

str name = argsGet(0);
print("Hello, " + name + "!");

if (argsHas("--verbose")) {
    print("Verbose mode enabled");
}
```

### VUI Library
```vplus
use vui;

int window = vuiWindow("My App", 400, 300);
int label = vuiLabel(window, "Welcome!", 20, 20, 360, 30);
int button = vuiButton(window, "Click Me", 150, 100, 100, 35);

vuiShow(window);
vuiRun();
```

## Snippet Categories

### Language (vplus.json)
- Variables: `int`, `float`, `str`, `bool`
- Control flow: `if`, `ifelse`, `while`, `for`
- Functions: `func`, `main`
- OOP: `blueprint`, `record`
- Other: `match`, `try`, comments

### Time Library (time.json)
- Timestamps: `time`, `timeMs`, `timeUs`, `clock`
- Sleep: `sleep`, `sleepUs`
- Date/Time: `year`, `month`, `day`, `hour`, `minute`, `second`
- Utilities: `weekday`, `yearday`, `benchmark`

### IO Library (io.json)
- Input: `input`, `inp`
- Files: `readFile`, `writeFile`, `appendFile`, `fileExists`
- Templates: `ioread`, `iolog`, `ioinput`

### Args Library (args.json)
- Import: `use args`
- Functions: `argsCount`, `argsGet`, `argsHas`, `argsGetValue`
- Templates: `argsparse`, `argsflags`

### VUI Library (vui.json)
- Widgets: `vuiWindow`, `vuiButton`, `vuiLabel`, `vuiInput`
- Actions: `vuiShow`, `vuiRun`, `vuiSetText`, `vuiGetText`
- Dialogs: `vuiMessageBox`
- Templates: `vuiapp`, `vuiform`, `vuicalc`

### Standard Library (stdlib.json)
- Math: `sqrt`, `pow`, `abs`, `floor`, `ceil`, `round`
- Strings: `toUpper`, `toLower`, `substring`, `split`
- Arrays: `push`, `pop`, `map`, `filter`, `sort`
- And more...

## File Icons

The extension includes custom icons for `.vp` files. To enable:

1. Press `Ctrl+Shift+P`
2. Type "File Icon Theme"
3. Select "V+ Icons"

## Keyboard Shortcuts

- `Ctrl+Space` - Trigger IntelliSense
- `Tab` - Expand snippet
- `Ctrl+/` - Toggle line comment
- `Shift+Alt+A` - Toggle block comment

## Requirements

- VSCode 1.50.0 or higher
- V+ compiler installed

## Important Notes

### Context-Aware Snippets
VSCode extensions cannot automatically show/hide snippets based on file content (like `use` statements) without implementing a full Language Server Protocol (LSP). This means:

- All library snippets are visible in all `.vp` files
- You'll see suggestions for `time`, `io`, `vui`, and `args` functions even if not imported
- The V+ compiler will show errors if you use functions without importing their library

To use library functions, always add the import at the top:
```vplus
use time;  // For time functions
use io;    // For input/output functions
use vui;   // For GUI functions
use args;  // For command-line arguments
```

### Library Differences
- **io library** (`use io;`) - Interactive input/output during program execution
  - `input()` - Ask user for input while program is running
  - `readFile()`, `writeFile()` - File operations
  
- **args library** (`use args;`) - Command-line arguments passed when starting program
  - `argsGet()` - Get arguments from command line
  - `argsHas()` - Check for flags like `--verbose`

## Known Issues

None currently. Please report issues on GitHub.

## Release Notes

### 2.0.0 (2026-03-07)
- Added Time library snippets (15+)
- Added IO library snippets (10+)
- Added VUI library snippets (15+)
- Added Args library snippets (7+)
- Added complete app templates
- Improved snippet descriptions
- Better IntelliSense support
- Note: Context-aware snippets require LSP implementation (not available yet)

### 1.2.0 (2026-03-05)
- Added icon theme
- Added file icons for .vp files

### 1.1.0 (2026-03-05)
- Added 60+ standard library snippets
- Improved syntax highlighting

### 1.0.0 (2026-03-05)
- Initial release
- Basic syntax highlighting
- 17 code snippets

## Contributing

Contributions are welcome! Please submit issues and pull requests on GitHub.

## License

MIT License - see LICENSE file for details.

## Links

- [VSCode Extension Technical Notes](../VSCODE_EXTENSION_NOTES.md)
- [V+ Documentation](../VUI_GUIDE.md)
- [Time Library Guide](../VUI_GUIDE.md)
- [IO Library Guide](../IO_GUIDE.md)
- [VUI Library Guide](../VUI_GUIDE.md)

---

**Enjoy coding in V+!** 🚀
