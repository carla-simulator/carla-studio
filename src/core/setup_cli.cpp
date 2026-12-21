// Copyright (C) 2026 Abdul, Hashim.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// carla-studio-cli_setup  — headless setup + build runner
//
// Usage:
//   carla-studio setup --directory <dir> --release <ver>
//       Fetch the GitHub release matching <ver> and download + extract the
//       Linux tarball (mirrors GUI: Cfg → Install / Update CARLA…).
//
//   carla-studio build --directory <dir> --branch <branch> [--engine <ue-path>]
//       Clone CARLA <branch> into <dir> and build with UE at <ue-path>.
//       Set CARLA_LONG_TESTS=1 to run in test mode (env-gated, takes ~2h).
//
// In every mode the tool probes for and auto-installs missing dependencies.

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QThread>
#ifdef Q_OS_WIN
#include <io.h>
#define isatty _isatty
#else
#include <unistd.h>
#endif
#include "integrations/auth/github_auth.h"
#include "setup/carla_branches.h"
#include "setup/patch_apply.h"

#include "setup/prereq_probe.h"

namespace {

QTextStream &out() { static QTextStream s(stdout); return s; }
QTextStream &err() { static QTextStream s(stderr); return s; }

static bool g_patch_only = false;  // --patch-only: apply the macOS port patches and stop
static bool g_no_patch = false;    // --no-patch: do not apply Studio's macOS port patches
static bool g_native = false;      // --native: CMake steps instead of CarlaSetup.sh (always on macOS)
static bool g_build_only = false;  // --build-only: use <dir> as is, no clone or pull
static bool g_progress = false;
static int  g_jobs = 0;              // --jobs N: parallel build jobs (0 = automatic)
static bool g_prepare_python = false;  // --prepare-python: create the private Python environment for the Python API, then stop
static bool g_check = false;         // --check: only report what is missing, change nothing (exit 1 if any)
static bool g_yes = false;           // --yes: answer every question with the default (yes)
static bool g_prereqs_only = false;  // --prereqs-only: install/check tools, then stop

static void log(const QString &line) { out() << "[setup] " << line << "\n"; out().flush(); }
static void logErr(const QString &line) { err() << "[setup] ERROR: " << line << "\n"; err().flush(); }

static QString run_cmd(const QString &cmd, int timeout_ms = 300000) {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-c" << cmd);
    p.waitForFinished(timeout_ms);
    return QString::fromLocal8Bit(p.readAllStandardOutput() + p.readAllStandardError()).trimmed();
}

static bool run_interactive(const QString &cmd) {
    log("Running: " + cmd);
    QProcess p;
    p.setProcessChannelMode(QProcess::ForwardedChannels);
    p.start("/bin/bash", QStringList() << "-c" << cmd);
    p.waitForFinished(7200000);
    return p.exitCode() == 0;
}


// Questions to the user (the GUI runs this in a terminal window). --yes answers them all;
// with no terminal attached the answer is "no" so nothing is installed behind anyone's back.
static bool ask(const QString &question) {
    if (g_check) { log(question + " -> missing"); return false; }
    if (g_yes) { log(question + " -> yes (--yes)"); return true; }
    if (!isatty(0)) { log(question + " -> no (not interactive; pass --yes)"); return false; }
    out() << "[setup] " << question << " [Y/n] "; out().flush();
    char buf[16] = {0};
    if (!fgets(buf, sizeof buf, stdin)) return false;
    return buf[0] != 'n' && buf[0] != 'N';
}

#ifdef Q_OS_MACOS
static void wait_enter(const QString &what) {
    if (g_yes || !isatty(0)) return;
    out() << "[setup] " << what << "  Press Enter to continue. "; out().flush();
    char buf[16]; (void)!fgets(buf, sizeof buf, stdin);
}

// Everything a Mac needs before CARLA can be built: Xcode, Homebrew, Rosetta (Unreal's build
// tool ships an Intel-only protoc), then the brew packages. Returns false if the user declines
// or a step fails; each step says what to do by hand.
static bool ensure_mac_toolchain() {
    if (run_cmd("xcodebuild -version 2>/dev/null | head -1", 8000).isEmpty()) {
        if (g_check) { log("Xcode is missing or not selected."); return false; }
        log("Xcode (the full app, not only the command-line tools) is required to build Unreal Engine.");
        run_cmd("open 'macappstore://apps.apple.com/app/xcode/id497799835' >/dev/null 2>&1", 5000);
        wait_enter("Install Xcode from the App Store window that just opened, open it once, then");
        if (run_interactive("sudo xcode-select -s /Applications/Xcode.app/Contents/Developer && "
                            "sudo xcodebuild -license accept 2>&1") == false) {
            logErr("Xcode is not usable yet. Install it, then run this again.");
            return false;
        }
    }
    if (run_cmd("command -v brew", 3000).isEmpty()) {
        if (!ask("Homebrew is missing. Install it now?")) { logErr("Homebrew is required."); return false; }
        if (!run_interactive("/bin/bash -c \"$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)\" 2>&1")) {
            logErr("Homebrew install failed."); return false;
        }
        qputenv("PATH", "/opt/homebrew/bin:/usr/local/bin:" + qgetenv("PATH"));
    }
    if (run_cmd("uname -m", 3000) == "arm64" && !QFileInfo::exists("/Library/Apple/usr/share/rosetta/rosetta")) {
        if (g_check) { log("Rosetta is missing."); return false; }
        if (ask("Rosetta is missing (Unreal's build tool needs it on Apple Silicon). Install it now?"))
            run_interactive("sudo softwareupdate --install-rosetta --agree-to-license 2>&1");
    }
    return true;
}
#endif

static bool ensure_prereqs() {
    using namespace carla_studio::setup_wizard;
#ifdef Q_OS_MACOS
    if (!ensure_mac_toolchain()) return false;
#endif
    struct Tool { QString name; QString pkg; };
#ifdef Q_OS_MACOS
    const QList<Tool> tools = {
        {"git", "git"}, {"git-lfs", "git-lfs"}, {"cmake", "cmake"}, {"ninja", "ninja"},
        {"python3.10", "python@3.10"}, {"wget", "wget"}, {"curl", "curl"},
    };
#else
    const QList<Tool> tools = {
        {"git",     "git"},
        {"git-lfs", "git-lfs"},
        {"cmake",   "cmake"},
        {"ninja",   "ninja-build"},
        {"python3", "python3"},
        {"pip3",    "python3-pip"},
        {"wget",    "wget"},
        {"tar",     "tar"},
        {"curl",    "curl"},
    };
#endif
    QStringList missing;
    for (const auto &t : tools) {
        const QString r = run_cmd(QString("command -v %1 2>/dev/null").arg(t.name), 3000);
        if (r.isEmpty()) missing << t.pkg;
    }
    if (missing.isEmpty()) { log("All prerequisites satisfied."); return true; }
    log("Missing tools: " + missing.join(", "));
    if (!ask("Install them now?")) { logErr("Cannot continue without them."); return false; }
    const QString pkgs = missing.join(' ');
#ifdef Q_OS_MACOS
    const bool ok = run_interactive(QString("brew install %1 2>&1").arg(pkgs));
    if (!ok) { logErr("brew install failed. Install manually: brew install " + pkgs); return false; }
#else
    const bool ok = run_interactive(QString("sudo apt-get install -y %1 2>&1").arg(pkgs));  // asks for the sudo password in the terminal
    if (!ok) {
        logErr("apt-get install failed. Run as root or install manually: " + pkgs);
        return false;
    }
#endif
    return true;
}

// ── GitHub release resolution — mirrors fetchCarlaReleases() in carla_studio.cpp ──

struct ReleaseAsset {
    QString name;
    QString downloadUrl;
    qint64  size = 0;
};
struct ReleaseInfo {
    QString tag;
    QList<ReleaseAsset> assets;
};

static QList<ReleaseInfo> fetch_releases_from_github() {
    QStringList curlArgs;
    curlArgs << "-fsSL"
             << "-H" << "Accept: application/vnd.github+json"
             << "-H" << "X-GitHub-Api-Version: 2022-11-28";
    const QString token = carla_studio::integrations::auth::github_token();
    if (!token.isEmpty())
        curlArgs << "-H" << QStringLiteral("Authorization: Bearer %1").arg(token);
    curlArgs << "https://api.github.com/repos/carla-simulator/carla/releases?per_page=60";

    QProcess curl;
    curl.start("curl", curlArgs);
    if (!curl.waitForFinished(20000)) {
        curl.kill(); curl.waitForFinished(1500);
        logErr("Release fetch timed out.");
        return {};
    }
    if (curl.exitCode() != 0) {
        logErr("curl failed: " + QString::fromLocal8Bit(curl.readAllStandardError()));
        return {};
    }

    QJsonParseError je;
    const auto doc = QJsonDocument::fromJson(curl.readAllStandardOutput(), &je);
    if (je.error != QJsonParseError::NoError || !doc.isArray()) {
        logErr("Release JSON parse failed: " + je.errorString());
        return {};
    }

    // Regex for markdown links: [name](url) — mirrors GUI fetchCarlaReleases().
    static const QRegularExpression kMdLink(
        QStringLiteral("\\[([^\\]]+)\\]\\(([^)\\s]+)\\)"));

    QList<ReleaseInfo> result;
    for (const QJsonValue &v : doc.array()) {
        if (!v.isObject()) continue;
        const auto o = v.toObject();
        ReleaseInfo r;
        r.tag = o.value("tag_name").toString();
        if (r.tag.isEmpty()) continue;

        QSet<QString> seen;

        // 1. Formal release assets (browser_download_url).
        for (const QJsonValue &av : o.value("assets").toArray()) {
            if (!av.isObject()) continue;
            const auto ao = av.toObject();
            ReleaseAsset a;
            a.name        = ao.value("name").toString();
            a.downloadUrl = ao.value("browser_download_url").toString();
            a.size        = qint64(ao.value("size").toDouble());
            if (!a.downloadUrl.isEmpty()) {
                seen.insert(a.name.toLower());
                r.assets.append(a);
            }
        }

        // 2. Markdown links in release body — CARLA stores its CDN links here.
        //    Mirrors the body-link parsing in fetchCarlaReleases() / carla_studio.cpp.
        const QString body = o.value("body").toString();
        auto it = kMdLink.globalMatch(body);
        while (it.hasNext()) {
            auto m = it.next();
            const QString name  = m.captured(1).trimmed();
            const QString url   = m.captured(2).trimmed();
            const QString lower = name.toLower();
            const bool archiveLike =
                lower.endsWith(".tar.gz") || lower.endsWith(".tgz") ||
                lower.endsWith(".zip")    || lower.endsWith(".tar.xz");
            if (!archiveLike || seen.contains(lower)) continue;
            seen.insert(lower);
            ReleaseAsset a;
            a.name        = name;
            a.downloadUrl = url;
            r.assets.append(a);
        }

        result.append(r);
    }
    return result;
}

// Mirrors pickAssetForMode(InstallSdk) from carla_studio.cpp:
// find asset starting with "carla_" (not "additionalmaps") ending with .tar.gz
static QString pick_linux_tarball(const ReleaseInfo &r) {
    for (const auto &a : r.assets) {
        const QString lower = a.name.toLower();
        if (lower.startsWith("carla_") && !lower.startsWith("additionalmaps")
            && lower.endsWith(".tar.gz"))
            return a.downloadUrl;
    }
    // fallback: any .tar.gz asset that isn't an additional-maps pack
    for (const auto &a : r.assets) {
        const QString lower = a.name.toLower();
        if (!lower.startsWith("additionalmaps") && lower.endsWith(".tar.gz"))
            return a.downloadUrl;
    }
    return {};
}

// Resolve version string to an actual download URL.
// Tries the tag as-is, with leading 'v', without leading 'v'.
// Returns empty string and logs a diagnostic if resolution fails.
static QString resolve_download_url(const QString &version,
                                    const QList<ReleaseInfo> &releases,
                                    QString &matchedTag) {
    const QStringList candidates = {
        version,
        "v" + version,
        version.startsWith('v') ? version.mid(1) : QString(),
    };
    for (const auto &r : releases) {
        for (const QString &c : candidates) {
            if (!c.isEmpty() && r.tag == c) {
                const QString url = pick_linux_tarball(r);
                if (!url.isEmpty()) { matchedTag = r.tag; return url; }
                // Tag found but no Linux tarball asset — log available assets.
                out() << "[setup] Release tag '" << r.tag
                      << "' found but no Linux .tar.gz asset. Assets in this release:\n";
                for (const auto &a : r.assets)
                    out() << "    " << a.name << "  " << a.downloadUrl << "\n";
                out().flush();
                return {};
            }
        }
    }
    return {};
}

static int setup_binary(const QString &directory, const QString &release) {
    log(QString("Setup: binary package%1 → %2")
        .arg(release.isEmpty() ? "" : " v" + release).arg(directory));

    if (!ensure_prereqs()) return 1;

    QDir().mkpath(directory);
    if (!QFileInfo(directory).isDir()) {
        logErr("Cannot create directory: " + directory);
        return 1;
    }
    if (release.isEmpty()) {
        logErr("No --release specified. Use: carla-studio setup --directory <dir> --release <version>");
        return 2;
    }

    log("Fetching release index from GitHub…");
    const QList<ReleaseInfo> releases = fetch_releases_from_github();
    if (releases.isEmpty()) {
        logErr("Could not fetch releases from GitHub. Check network / GITHUB_TOKEN.");
        return 1;
    }

    QString matchedTag;
    const QString url = resolve_download_url(release, releases, matchedTag);
    if (url.isEmpty()) {
        // Check if the tag exists at all or if asset resolution failed.
        const QStringList candidates = {release, "v" + release,
            release.startsWith('v') ? release.mid(1) : QString()};
        bool tagFound = false;
        for (const auto &r : releases)
            for (const QString &c : candidates)
                if (!c.isEmpty() && r.tag == c) { tagFound = true; break; }
        if (!tagFound) {
            logErr(QString("Tag '%1' not found in releases. Available:").arg(release));
            for (const auto &r : releases)
                out() << "  " << r.tag << "\n";
            out().flush();
        }
        // Asset-not-found diagnostics already printed by resolve_download_url().
        return 1;
    }

    log(QString("Matched release tag: %1").arg(matchedTag));
    log(QString("Download URL: %1").arg(url));

    const QString tarball = directory + "/CARLA_" + release + ".tar.gz";
    const QString wgetProgress = g_progress
        ? "--progress=bar:force:noscroll"
        : "-q --show-progress";
    const bool dl_ok = run_interactive(
        QString("wget -c %1 -O '%2' '%3' 2>&1").arg(wgetProgress, tarball, url));
    if (!dl_ok || !QFileInfo(tarball).exists()) {
        logErr("Download failed: " + url);
        return 1;
    }

    log("Extracting " + tarball + " → " + directory);
    const QString tarVerbose = g_progress ? "v" : "";
    const bool ex_ok = run_interactive(
        QString("tar -x%1zf '%2' -C '%3' 2>&1").arg(tarVerbose, tarball, directory));
    if (!ex_ok) { logErr("Extraction failed."); return 1; }

    log("Done. CARLA_ROOT=" + directory);
    return 0;
}

// True when `dir` accepts symlinks (exFAT and some network mounts do not).
static bool symlinks_supported(const QString &dir) {
    const QString probe = dir + "/.carla-studio-symlink-probe";
    QFile::remove(probe);
    const bool ok = QFile::link(dir, probe);
    QFile::remove(probe);
    return ok;
}

// CARLA 1.0 links the generated Unreal *.def files into the plugin folders;
// copy them instead when the source tree cannot hold symlinks. The edit is a
// plain text change to the checkout (undo with `git checkout Unreal/CMakeLists.txt`).
static bool patch_def_symlinks_to_copies(const QString &directory) {
    const QString path = directory + "/Unreal/CMakeLists.txt";
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QString before = QString::fromUtf8(f.readAll());
    f.close();
    static const QRegularExpression re(
        R"(-E create_symlink(\s+\$\{CMAKE_CURRENT_BINARY_DIR\}/\$\{DEF_FILE\}))");
    QString after = before;
    after.replace(re, "-E copy_if_different\\1");
    if (after == before) return true;  // already patched, or layout differs
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(after.toUtf8());
    return true;
}


// The engine is cloned (after asking) when the folder has no engine in it, then set up and its
// build tool built, so a first-time user never has to run Setup / GenerateProjectFiles by hand.
static bool ensure_engine(QString &engine_path, const QString &branch) {
    if (engine_path.isEmpty()) engine_path = QDir::homePath() + "/UnrealEngine";
    if (!QFileInfo(engine_path + "/Engine/Build/Build.version").exists()) {
        const QString ref = branch == "1.0" ? QStringLiteral("ue58-dev-carla") : QStringLiteral("ue5-dev-carla");
        log("No Unreal Engine in " + engine_path + ".");
        log("  CARLA needs its Unreal Engine fork (CarlaUnreal/UnrealEngine, branch " + ref + ").");
        log("  It is large (hours and hundreds of GB) and needs a GitHub account linked to Epic Games:");
        log("  https://www.unrealengine.com/ee-on-github");
        if (!ask("Clone it into " + engine_path + " now?")) return false;
        if (run_cmd("command -v gh", 3000).isEmpty() == false &&
            run_cmd("gh auth status >/dev/null 2>&1 && echo ok", 8000) != "ok") {
            log("Sign in to GitHub so the clone is allowed:");
            run_interactive("gh auth login 2>&1");
        }
        if (run_cmd("command -v gh", 3000).isEmpty() == false) run_cmd("gh auth setup-git 2>&1", 8000);
        if (!run_interactive(QString("git clone --depth 1 -b %1 https://github.com/CarlaUnreal/UnrealEngine.git '%2' 2>&1")
                                 .arg(ref, engine_path))) {
            logErr("Clone failed. Check your GitHub account is linked to Epic Games, and that git can sign in "
                   "(brew install gh && gh auth login), then run this again.");
            return false;
        }
    }
    return true;
}

static bool ensure_engine_tools(const QString &engine_path) {
    if (QFileInfo(engine_path + "/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll").exists()) return true;
#ifdef Q_OS_MACOS
    const char *setup = "Setup.command", *gen = "GenerateProjectFiles.command";
#else
    const char *setup = "Setup.sh", *gen = "GenerateProjectFiles.sh";
#endif
    log("Setting up the engine (downloads its dependencies, then builds its build tool)...");
    if (!run_interactive(QString("cd '%1' && ./%2 </dev/null 2>&1").arg(engine_path, setup))) {
        logErr("Engine setup failed."); return false;
    }
    if (!run_interactive(QString("cd '%1' && ./%2 2>&1").arg(engine_path, gen))) {
        logErr("Engine project generation failed."); return false;
    }
    return QFileInfo(engine_path + "/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll").exists();
}

// Unreal 5.5 and every later version (5.8, 5.9, ...) is supported; the version
// is only read to log it and to warn about a likely branch mismatch.
static void check_engine(const QString &engine_path, const QString &branch) {
    using namespace carla_studio::setup_wizard;
    if (engine_path.isEmpty()) return;
    const UnrealVersion v = read_unreal_version(engine_path);
    if (!v.valid()) {
        log("Engine: could not read Engine/Build/Build.version (continuing).");
        return;
    }
    log(QString("Engine: Unreal %1 (%2)").arg(v.text(), v.branch));
    if (!unreal_version_supported(v))
        logErr(QString("Unreal %1 is older than 5.5; CARLA's UE5 port needs 5.5 or newer.").arg(v.text()));
    if (branch == "1.0" && !(v.major > 5 || (v.major == 5 && v.minor >= 8)))
        log("  note: CARLA 1.0 is built against Unreal 5.8 or newer.");
    if ((branch == "ue5-dev" || branch == "ue5-dev-mac") && v.major == 5 && v.minor != 5)
        log("  note: this CARLA branch was written for Unreal 5.5.");
}


// CARLA's CMake stops with "Missing CARLA content" without this folder, so a fresh tree needs it.
static bool ensure_content(const QString &directory, const QString &branch) {
    const QString content = directory + "/Unreal/CarlaUnreal/Content/Carla";
    if (QFileInfo(content + "/Blueprints").isDir()) return true;  // the check CARLA's own CMake makes
    run_cmd("git lfs install --skip-repo 2>&1", 15000);
    if (QFileInfo(content + "/.git").exists()) {
        log("Finishing the CARLA content in " + content + " ...");  // a half-written clone: complete it in place
        if (!run_interactive(QString("git -C '%1' checkout -f HEAD && git -C '%1' lfs pull 2>&1").arg(content))) {
            logErr("Could not finish the content.");
            return false;
        }
        return true;
    }
    log("Cloning the CARLA content (large) into " + content + " ...");
    const QString ref = branch == "1.0" ? QStringLiteral("-b ue58-dev-carla ") : QString();
    QDir().mkpath(QFileInfo(content).absolutePath());
    if (!run_interactive(QString("git clone --progress --depth 1 %1https://bitbucket.org/carla-simulator/carla-content.git '%2' 2>&1")
                             .arg(ref, content))) {
        logErr("Content clone failed.");
        return false;
    }
    return true;
}

// CARLA packages its Python API with `python -m build` and wants numpy. Homebrew and recent Linux
// distributions mark their Python as externally managed, so pip refuses to install into it: use a private
// virtual environment instead (no password, nothing outside the cache folder is touched). Returns the Python
// to build with; on any failure the original one, so the build still gets its chance.
static QString ensure_python_env(const QString &py) {
    auto has = [](const QString &exe) {
        return run_cmd(QString("'%1' -c 'import build, numpy' >/dev/null 2>&1 && echo ok").arg(exe), 30000).endsWith("ok");
    };
    if (has(py)) return py;
    const QString venv = QDir::homePath() + "/.cache/carla-studio/pyenv";
    const QString vpy = venv + "/bin/python";
    if (!QFileInfo(vpy).exists()) {
        log("Creating a private Python environment for CARLA's Python API in " + venv);
        if (!run_interactive(QString("'%1' -m venv '%2' 2>&1").arg(py, venv))) {
            logErr("Could not create it (on Debian or Ubuntu: sudo apt install python3-venv). Continuing with " + py);
            return py;
        }
    }
    if (!has(vpy)) {
        log("Installing build, numpy, wheel and setuptools into it ...");
        if (!run_interactive(QString("'%1' -m pip install --upgrade pip build numpy wheel setuptools 2>&1").arg(vpy))) {
            logErr("pip could not install them (is this machine online?). Continuing with " + py);
            return py;
        }
    }
    return vpy;
}

// Native build: run the CMake steps from here instead of CarlaSetup.sh (bash/apt oriented,
// ROS2 on, installs the wheel into the system Python, and never builds the package target).
// Mirrors CARLA's `cmake --preset Release` (Ninja + CMake/Toolchain.cmake). Default on macOS;
// `--native` selects it on Linux.
static int build_source_native(const QString &directory, const QString &engine_path,
                              const QString &dlss, const QString &python,
                              const QString &maps, const QStringList &env_extra) {
    using namespace carla_studio::setup_wizard;
    if (engine_path.isEmpty()) {
        logErr("--native build needs --engine <Unreal Engine 5.5+ source dir>.");
        return 1;
    }
#ifdef Q_OS_MACOS
    // Studio embeds part of the macOS port for the time being (so end users can try CARLA on a Mac easily) and
    // applies it here: first the Unreal Engine one (it edits the build tool's own sources, so it has to
    // be in place before the tool is built), then the CARLA one. Idempotent; see src/patches/macos/README.md.
    if (!g_no_patch) {
        struct Step { const char *resource; QString dir; const char *what; bool engine; };
        const Step steps[] = {
            {":/patches/macos/unreal-5.8.patch", engine_path, "Unreal Engine macOS port", true},
            {":/patches/macos/carla-1.0.patch",  directory,   "CARLA macOS port",         false},
        };
        for (const Step &st : steps) {
            QString why;
            switch (studio::setup::applyEmbeddedPatch(QString::fromLatin1(st.resource), st.dir, &why)) {
            case studio::setup::PatchResult::AlreadyApplied:
                log(QString("%1: already in %2").arg(QString::fromLatin1(st.what), st.dir));
                break;
            case studio::setup::PatchResult::Applied:
                log(QString("%1: applied to %2").arg(QString::fromLatin1(st.what), st.dir));
                if (st.engine && QFileInfo(st.dir + "/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll").exists()) {
                    logErr("The Unreal build tool was built before this patch. Rebuild it, then run this again:");
                    log("  " + st.dir + "/Engine/Build/BatchFiles/BuildUBT.sh   (or GenerateProjectFiles.command)");
                    return 1;
                }
                break;
            case studio::setup::PatchResult::DoesNotApply:
                logErr(QString("%1 does not fit %2.").arg(QString::fromLatin1(st.what), st.dir));
                log("  Expected CARLA 1.0 (tag 1.0) and the CarlaUnreal Unreal Engine 5.8 (branch ue58-dev-carla).");
                log("  " + why);
                log("  If this tree already has its own macOS changes, pass --no-patch.");
                return 1;
            case studio::setup::PatchResult::Error:
                logErr(QString("%1 could not be applied: %2").arg(QString::fromLatin1(st.what), why));
                return 1;
            }
        }
        if (g_patch_only) { log("Patches done (--patch-only): not building."); return 0; }
    }
#endif
    if (!ensure_engine_tools(engine_path)) return 1;
    QString py = python;
#ifdef Q_OS_MACOS
    if (py.isEmpty()) py = run_cmd("command -v python3.10 2>/dev/null", 3000);
#else
    if (py.isEmpty()) py = run_cmd("command -v python3 2>/dev/null", 3000);
#endif
    if (py.isEmpty()) {
        logErr("Python not found (pass --python <exe>) - CARLA's package target builds the Python API.");
        return 1;
    }
    py = ensure_python_env(py);
    // Same rule as the Studio Makefile: all cores, capped at ~2 GB of RAM per job.
#ifdef Q_OS_MACOS
    const qint64 memGb = run_cmd("sysctl -n hw.memsize 2>/dev/null", 3000).toLongLong() / 1073741824LL;
#else
    const qint64 memGb = run_cmd("awk '/MemTotal/{print $2}' /proc/meminfo 2>/dev/null", 3000).toLongLong() / 1048576LL;
#endif
    const int autoJobs = qMax(2, qMin(QThread::idealThreadCount(), static_cast<int>(memGb / 2)));
    const int jobs = g_jobs > 0 ? g_jobs : autoJobs;
    const QString build = directory + "/Build";
    const QString env = (env_extra + QStringList{QString("CARLA_UNREAL_ENGINE_PATH='%1'").arg(engine_path)}).join(' ') + " ";
    log(QString("native build: engine=%1 python=%2 jobs=%3").arg(engine_path, py).arg(jobs));

    const QString configure = QString(
        "cd '%1' && %2cmake -S . -B '%3' -G Ninja -DCMAKE_BUILD_TYPE=Release "
        "-DCMAKE_TOOLCHAIN_FILE='%1/CMake/Toolchain.cmake' -DCARLA_UNREAL_ENGINE_PATH='%4' "
        "-DBUILD_CARLA_CLIENT=ON -DBUILD_CARLA_SERVER=ON -DBUILD_CARLA_UNREAL=ON "
        "-DBUILD_PYTHON_API=ON -DPython_EXECUTABLE='%5' -DPython3_EXECUTABLE='%5' "
        "-DENABLE_ROS2=OFF -DCARLA_UNREAL_PACKAGE_NO_COMPRESSION=ON -DCARLA_MAPS_TO_COOK='%6' "
        "-DCARLA_DLSS_SDK_PATH='%7' 2>&1")
        .arg(directory, env, build, engine_path, py, maps, dlss.isEmpty() ? QStringLiteral("disabled") : dlss);
    if (!run_interactive(configure)) { logErr("CMake configure failed."); return 1; }
    for (const char *target : {"carla-client", "carla-unreal-package-shipping"}) {
        log(QString("Building target %1 ...").arg(target));
        if (!run_interactive(QString("cd '%1' && %2cmake --build '%3' --target %4 -j%5 2>&1")
                                 .arg(directory, env, build).arg(target).arg(jobs))) {
            logErr(QString("Target %1 failed. Check output above.").arg(target));
            return 1;
        }
    }
    log("Build complete. CARLA_ROOT=" + directory);
    return 0;
}

static int build_source_with_engine(const QString &directory, const QString &branch,
                                    const QString &engine_path, const QString &dlss,
                                    const QString &tmpdir, const QString &python,
                                    const QString &maps);

static int build_source(const QString &directory, const QString &branch,
                        const QString &engine_path, const QString &dlss,
                        const QString &tmpdir, const QString &python,
                        const QString &maps) {
    log(QString("Build: branch=%1  engine=%2  dest=%3")
        .arg(branch)
        .arg(engine_path.isEmpty() ? "(auto)" : engine_path)
        .arg(directory));

    if (!ensure_prereqs()) return 1;
    if (g_prereqs_only) { log("Prerequisites are in place."); return 0; }
    if (g_prepare_python) {
        QString py = python.isEmpty() ? run_cmd("command -v python3.10 python3 2>/dev/null | head -1", 3000) : python;
        if (py.isEmpty()) { logErr("Python not found (pass --python <exe>)."); return 1; }
        const QString used = ensure_python_env(py);
        log("Python for the build: " + used);
        return 0;
    }
#ifdef Q_OS_MACOS
    const bool needEngine = true;
#else
    const bool needEngine = g_native;
#endif
    QString engine = engine_path;
    if (needEngine && !ensure_engine(engine, branch)) return 1;
    return build_source_with_engine(directory, branch, engine, dlss, tmpdir, python, maps);
}

static int build_source_with_engine(const QString &directory, const QString &branch,
                                    const QString &engine_path, const QString &dlss,
                                    const QString &tmpdir, const QString &python,
                                    const QString &maps) {
    check_engine(engine_path, branch);
#ifdef Q_OS_MACOS
    const bool nativeBuild = true;
#else
    const bool nativeBuild = g_native;
#endif
    if (nativeBuild && !ensure_content(directory, branch)) return 1;

    if (g_build_only) {
        log("--build-only: using " + directory + " as is (no clone, no pull).");
    } else if (!QFileInfo(directory + "/.git").exists()) {
        QDir().mkpath(directory);
        log("Cloning carla-simulator/carla @ " + branch + " into " + directory);
        const QString gitProgress = g_progress ? "--progress" : "-q";
        const QString clone_cmd = QString(
            "git clone --depth 1 %1 -b '%2' "
            "https://github.com/carla-simulator/carla.git '%3' 2>&1")
            .arg(gitProgress, branch, directory);
        if (!run_interactive(clone_cmd)) { logErr("git clone failed."); return 1; }
        log("Initialising submodules...");
        const bool content_ok = run_interactive(
            QString("cd '%1' && git submodule update --init --recursive 2>&1").arg(directory));
        if (!content_ok) { logErr("Submodule checkout failed."); return 1; }
    } else {
        log("Repo already present — pulling latest.");
        run_interactive(QString("cd '%1' && git pull 2>&1").arg(directory));
    }

    QStringList env_extra;
    if (!engine_path.isEmpty()) {
        env_extra << QString("UNREAL_ENGINE_PATH='%1'").arg(engine_path);
        env_extra << QString("CARLA_UNREAL_ENGINE_PATH='%1'").arg(engine_path);
        env_extra << QString("UE5_ROOT='%1'").arg(engine_path);
        env_extra << QString("UE4_ROOT='%1'").arg(engine_path);
    }
    // "disabled" builds without the NVIDIA DLSS SDK; otherwise CarlaSetup.sh
    // fetches the SDK itself.
    if (!dlss.isEmpty()) env_extra << QString("DLSS_SDK='%1'").arg(dlss);

    if (!symlinks_supported(directory)) {
        log("Source tree does not support symlinks (exFAT or similar).");
        if (patch_def_symlinks_to_copies(directory))
            log("  Unreal/CMakeLists.txt: .def symlinks replaced by copies.");
        else
            logErr("  Could not patch Unreal/CMakeLists.txt for copies.");
        // Python build venvs also need symlinks, so TMPDIR must be elsewhere.
        QString tmp = tmpdir;
        if (tmp.isEmpty()) tmp = QDir::homePath() + "/.cache/carla-studio/tmp";
        QDir().mkpath(tmp);
        log("  TMPDIR set to " + tmp + " (needs symlink support).");
        env_extra << QString("TMPDIR='%1'").arg(tmp);
    } else if (!tmpdir.isEmpty()) {
        env_extra << QString("TMPDIR='%1'").arg(tmpdir);
    }
    const QString env_prefix = env_extra.isEmpty() ? "" : env_extra.join(' ') + " ";

#ifdef Q_OS_MACOS
    const bool native = true;
#else
    const bool native = g_native;
#endif
    if (native)
        return build_source_native(directory, engine_path, dlss, python,
                                   maps.isEmpty() ? QStringLiteral("/Game/Carla/Maps/Town01_Opt") : maps, env_extra);
    log("Running CarlaSetup.sh --skip-prerequisites --interactive (first build takes ~2h)...");
    const bool make_ok = run_interactive(
        QString("cd '%1' && %2bash CarlaSetup.sh --skip-prerequisites --interactive 2>&1").arg(directory, env_prefix));
    if (!make_ok) { logErr("CarlaSetup.sh failed. Check output above."); return 1; }

    log("Build complete. CARLA_ROOT=" + directory);
    return 0;
}

}

int carla_cli_setup_main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();
    // Homebrew is not on the PATH of a GUI-launched terminal.
    qputenv("PATH", "/opt/homebrew/bin:/usr/local/bin:" + qgetenv("PATH"));

    QString directory;
    QString release;
    QString branch;
    QString engine_path;
    QString dlss;
    QString tmpdir;
    QString python;
    QString maps;
    bool build_only = false;

    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == "--progress") { g_progress = true; continue; }
        const QString a = args[i];
        if ((a == "--directory" || a == "-d") && i + 1 < args.size())
            directory = args[++i];
        else if ((a == "--release" || a == "-r") && i + 1 < args.size())
            release = args[++i];
        else if ((a == "--branch" || a == "-b") && i + 1 < args.size())
            branch = args[++i];
        else if ((a == "--engine" || a == "-e") && i + 1 < args.size())
            engine_path = args[++i];
        else if (a == "--dlss" && i + 1 < args.size())
            dlss = args[++i];
        else if (a == "--tmpdir" && i + 1 < args.size())
            tmpdir = args[++i];
        else if (a == "--python" && i + 1 < args.size())
            python = args[++i];
        else if (a == "--maps" && i + 1 < args.size())
            maps = args[++i];
        else if (a == "--native") {
            g_native = true;
        }
        else if (a == "--jobs" && i + 1 < args.size()) { g_jobs = qMax(1, args[++i].toInt()); }
        else if (a == "--yes" || a == "-y") { g_yes = true; }
        else if (a == "--prereqs-only") { g_prereqs_only = true; }
        else if (a == "--check") { g_check = true; }
        else if (a == "--prepare-python") { g_prepare_python = true; }
        else if (a == "--no-patch") {
            g_no_patch = true;
        }
        else if (a == "--patch-only") {
            g_patch_only = true;
        }
        else if (a == "--build-only") {
            build_only = true;
            g_build_only = true;
        }
    }

    if (directory.isEmpty()) {
        err() << "Usage:\n"
              << "  carla-studio setup --directory <dir> --release <ver> [--progress]\n"
              << "  carla-studio build --directory <dir> --branch <branch> [--engine <path>] [--dlss <path|disabled>] [--tmpdir <dir>] [--python <exe>] [--maps </Game/..+..>] [--native] [--no-patch] [--patch-only] [--jobs <n>] [--yes] [--prereqs-only] [--prepare-python] [--progress]\n";
        return 2;
    }

    if (!branch.isEmpty() || build_only || g_prereqs_only || g_prepare_python) {
        // --build-only uses the directory as it is (no clone), so any branch name is only a label.
        if (branch.isEmpty()) branch = build_only ? QStringLiteral("1.0") : studio::setup::defaultCarlaBranch();
        if (!build_only && !studio::setup::carlaBranchAllowed(branch)) {
            logErr(QString("Branch '%1' is not supported on this platform.").arg(branch));
            log("  Allowed here: " + studio::setup::supportedCarlaBranches().join(", ")
                + "  (pass --build-only to build a tree you already have).");
            return 2;
        }
        return build_source(directory, branch, engine_path, dlss, tmpdir, python, maps);
    }
    return setup_binary(directory, release);
}
