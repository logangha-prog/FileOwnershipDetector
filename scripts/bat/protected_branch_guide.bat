@echo off
echo Enhanced File Ownership Detector - Updated with Protected Branch Logic!
echo ========================================================================
echo.
echo Your tool is compiled and ready at: build\FileOwnershipDetectorPersonal.exe
echo.
echo 🎯 KEY FEATURES:
echo    ✅ Protected branch auto-discard (develop, develop-sigma, develop_sigma)
echo    ✅ Branch-specific analysis (--branch parameter)  
echo    ✅ Personal change identification (your Git identity: huertaga)
echo    ✅ Separates YOUR changes from OTHERS
echo    ✅ Prevents accidental commits to wrong branch
echo    ✅ Works from any directory with repository path
echo.
echo 🛡️ PROTECTED BRANCH BEHAVIOR:
echo    If you run WITHOUT --branch parameter on:
echo    - develop
echo    - develop-sigma 
echo    - develop_sigma
echo    → ALL UNSTAGED CHANGES WILL BE AUTOMATICALLY DISCARDED!
echo.
echo 📋 USAGE EXAMPLES:
echo.
echo 1. On protected branch (auto-discard unstaged changes):
echo    build\FileOwnershipDetectorPersonal.exe "D:\app\Practice\WSElina\Elina"
echo    → Executes: git checkout -- . && git clean -fd
echo.
echo 2. Branch-protected analysis (RECOMMENDED):
echo    build\FileOwnershipDetectorPersonal.exe --branch gabriel/my-feature "D:\app\Practice\WSElina\Elina"
echo    → Only runs if you're on gabriel/my-feature branch
echo.
echo 3. Auto-commit on your branch:
echo    build\FileOwnershipDetectorPersonal.exe --branch gabriel/my-feature --auto-commit "D:\app\Practice\WSElina\Elina"
echo.
echo ⚠️  SAFETY WARNING:
echo    Running without --branch on develop/develop-sigma will discard ALL your changes!
echo    Always use --branch parameter when you want to preserve your work!
echo.
echo 🚀 READY TO USE! Test with your real repository path.