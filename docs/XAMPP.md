# Hosting Vibe Compilers with XAMPP

XAMPP runs **Apache** (the web server) and **PHP**. The web page is plain HTML/CSS/JavaScript. When you press **Run**, the page sends your code to `web/public/api/compile.php`, which runs our compiler `mcc.exe` and returns the result. The compiler itself is the same C program built from Flex + Bison; PHP only starts it.

## 1. Install XAMPP
Download XAMPP for Windows from the official Apache Friends site and install it (default folder `C:\xampp`). Only **Apache** is needed. MySQL is not used.

## 2. Put the project into `htdocs`
Extract `vibe-compilers.zip` into `C:\xampp\htdocs\`, so that you get:

```
C:\xampp\htdocs\vibe-compilers\
    index.html          ← entry page
    mcc.exe             ← the compiler (already built)
    web\public\         ← the page + api\compile.php, api\examples.php
    examples\           ← example programs shown in the page
    src\  tests\  docs\  Makefile ...
```

The folder name `vibe-compilers` is only part of the address; you may rename it.

## 3. Start Apache
Open the **XAMPP Control Panel** and click **Start** next to **Apache**.

## 4. Open the compiler
In a browser, go to **http://localhost/vibe-compilers/**. You are redirected to `http://localhost/vibe-compilers/web/public/`.

Choose a language, load an example, and press **▶ Run** (or Ctrl+Enter). The output appears in the terminal under the editor.

## If something goes wrong

| Problem | What to do |
|---|---|
| Page shows "The compiler (mcc) was not found" | `mcc.exe` must be in the project folder (next to `index.html`). It is included in the zip. If you deleted it or changed the C code, rebuild it: open PowerShell in the project folder and run `.\build_windows.bat` (needs `win_flex`, `win_bison`, `gcc`). |
| "the server did not answer with JSON" with PHP text | PHP printed an error. Check that XAMPP's PHP version is **7.4 or newer** (XAMPP Control Panel → Apache → Config, or open `http://localhost/dashboard/phpinfo.php`). |
| "could not start the compiler" | `proc_open` is disabled in `C:\xampp\php\php.ini`. Remove `proc_open` from the `disable_functions =` line and restart Apache. (It is enabled by default.) |
| Port 80 is already in use (Apache will not start) | Close Skype/IIS or change Apache's port in XAMPP (Config → httpd.conf → `Listen 8080`), then open `http://localhost:8080/vibe-compilers/`. |
| The examples menu is empty | The `examples` folder must be next to `index.html`. |
| Windows SmartScreen / antivirus blocks `mcc.exe` | It is our own compiler, built locally. Allow it, or rebuild it with `.\build_windows.bat`. |

## Linux / macOS XAMPP
`mcc.exe` only runs on Windows. On Linux/macOS, build the compiler first in the project folder with `make` (needs `flex`, `bison`, `gcc`). That creates `mcc`, which `compile.php` uses automatically. Make sure Apache's user may execute it: `chmod +x mcc`.

## Without XAMPP
The Python server does the same job: `make web` (or `python web/server.py`), then open http://127.0.0.1:8000.

## Updating the zip after changes
In the project folder, first `make` (so `mcc.exe` is up to date), then `make dist` (or `python tools/make_zip.py`). The zip is written to `dist/vibe-compilers.zip`.
