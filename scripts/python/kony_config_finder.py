#!/usr/bin/env python3
"""
Kony Project Line Ending Configuration Finder

This tool searches for Kony configuration files and settings that control
line endings, helping you configure Kony to save files consistently.

Usage:
    python kony_config_finder.py [kony_installation_path]
    
Example:
    python kony_config_finder.py "D:\KonyVisualizerEnterprise8.4.20.0\Kony_Visualizer_Enterprise"
"""

import os
import json
import xml.etree.ElementTree as ET
from pathlib import Path
import re
import sys
import argparse

class KonyConfigFinder:
    def __init__(self, project_root=".", kony_installation=None, read_only=True):
        self.project_root = Path(project_root)
        self.kony_installation = Path(kony_installation) if kony_installation else None
        self.found_configs = []
        self.read_only = read_only  # Safety flag - prevents any file modifications
    
    def resolve_shortcut_target(self, shortcut_path):
        """Resolve a Windows .lnk shortcut to its target path"""
        try:
            import win32com.client
            shell = win32com.client.Dispatch("WScript.Shell")
            shortcut = shell.CreateShortCut(str(shortcut_path))
            return shortcut.Targetpath
        except ImportError:
            # Fallback: try using PowerShell
            try:
                import subprocess
                result = subprocess.run([
                    "powershell", "-Command", 
                    f"(New-Object -ComObject WScript.Shell).CreateShortcut('{shortcut_path}').TargetPath"
                ], capture_output=True, text=True, timeout=10)
                
                if result.returncode == 0:
                    return result.stdout.strip()
            except Exception:
                pass
        except Exception:
            pass
        
        return None
        
    def find_kony_config_files(self):
        """Find all potential Kony configuration files"""
        
        print("🔍 Searching for Kony Configuration Files...")
        print("=" * 50)
        
        # Kony Visualizer IDE installation and configuration locations
        kony_install_locations = [
            # Common Kony Visualizer installation paths
            r"C:\Kony",
            r"C:\Program Files\Kony",
            r"C:\Program Files (x86)\Kony", 
            r"D:\Kony",
            os.path.expanduser("~/Kony"),
            
            # Kony workspace locations (where IDE config is actually stored)
            os.path.expanduser("~/KonyWorkspace"),
            os.path.expanduser("~/Documents/KonyWorkspace"),
            os.path.expanduser("~/.kony"),
            os.path.expanduser("~/Kony/workspace"),
            r"C:\KonyWorkspace",
            r"D:\KonyWorkspace",
            
            # Eclipse-style workspace locations (Kony is Eclipse-based)
            os.path.expanduser("~/eclipse-workspace"),
            os.path.expanduser("~/workspace"),
        ]
        
        # Also check Start Menu shortcuts to find actual installation
        start_menu_paths = [
            os.path.expanduser(r"~\AppData\Roaming\Microsoft\Windows\Start Menu\Programs\Kony"),
            r"C:\ProgramData\Microsoft\Windows\Start Menu\Programs\Kony",
        ]
        
        # Configuration files to look for in Kony installations
        kony_config_patterns = [
            # Kony Visualizer IDE settings
            "**/eclipse.ini",
            "**/configuration/config.ini", 
            "**/.metadata/.plugins/org.eclipse.core.runtime/.settings/*.prefs",
            "**/workspace/.metadata/.plugins/org.eclipse.core.runtime/.settings/org.eclipse.core.resources.prefs",
            
            # Kony specific configuration
            "**/KonyVisualizerEnterprise.ini",
            "**/Visualizer.ini",
            "**/workspace/.metadata/.plugins/*/pref_store.ini",
            
            # Build tool configurations
            "**/build-tools/*/config/*.properties",
        ]
        
        # Project-level files (in current directory)  
        project_patterns = [
            "projectProperties.json",
            "HeadlessBuild.properties",
            ".editorconfig",
            ".gitattributes"
        ]
        
        found_files = []
        
        print("🔍 Searching for Kony Visualizer IDE installations...")
        
        # First, look for Kony IDE installations
        kony_installations = []
        
        # If user provided a specific installation path, use it first
        if self.kony_installation and self.kony_installation.exists():
            kony_installations.append(self.kony_installation)
            print(f"   ✅ Using provided Kony installation: {self.kony_installation}")
        
        # Check common installation paths as fallback
        for install_path in kony_install_locations:
            if os.path.exists(install_path):
                install_path_obj = Path(install_path)
                if install_path_obj not in kony_installations:
                    kony_installations.append(install_path_obj)
                    print(f"   ✅ Found Kony installation: {install_path}")
        
        # Check Start Menu shortcuts and look for workspace locations
        print("   🔍 Checking Start Menu shortcuts...")
        for start_menu_path in start_menu_paths:
            if os.path.exists(start_menu_path):
                print(f"   📁 Found Kony Start Menu: {start_menu_path}")
                
                # Look for .lnk files and try to resolve their targets
                try:
                    for lnk_file in Path(start_menu_path).glob("*.lnk"):
                        target_path = self.resolve_shortcut_target(lnk_file)
                        if target_path and os.path.exists(target_path):
                            print(f"   🔍 Shortcut points to: {target_path}")
                            
                            # The executable location helps us find workspace directories
                            exe_dir = Path(target_path).parent
                            
                            # Look for common Kony workspace locations relative to executable
                            potential_workspaces = [
                                # Kony workspace is often in user's home directory
                                Path.home() / "KonyWorkspace",
                                Path.home() / "Kony" / "workspace", 
                                # Or sometimes relative to installation
                                exe_dir / "workspace",
                                exe_dir.parent / "workspace",
                                # Check if there's a configuration folder
                                exe_dir / "configuration",
                                exe_dir.parent / "configuration"
                            ]
                            
                            for workspace in potential_workspaces:
                                if workspace.exists() and workspace not in kony_installations:
                                    kony_installations.append(workspace)
                                    print(f"   ✅ Found Kony workspace: {workspace}")
                                    
                except Exception as e:
                    print(f"   ⚠️  Could not resolve shortcuts: {e}")
        
        if not kony_installations:
            print("   ⚠️  No Kony installations found in common locations")
            print("   💡 You may need to configure Kony Visualizer manually")
        else:
            print(f"   🎉 Found {len(kony_installations)} Kony installation(s)")
        
        # Search for configuration files in Kony installations
        for kony_path in kony_installations:
            print(f"\n🔧 Searching configuration in: {kony_path}")
            for pattern in kony_config_patterns:
                matches = list(kony_path.glob(pattern))
                for match in matches:
                    if match.is_file():
                        found_files.append(match)
                        try:
                            print(f"   📄 {match.relative_to(kony_path)}")
                        except ValueError:
                            print(f"   📄 {match}")
        
        print(f"\n📁 Searching project-level configuration...")
        
        # Then search project-level patterns
        for pattern in project_patterns:
            if "**" in pattern:
                # Use recursive glob for patterns with **
                matches = list(self.project_root.glob(pattern))
            else:
                # Direct file check
                file_path = self.project_root / pattern
                matches = [file_path] if file_path.exists() else []
            
            for match in matches:
                if match.is_file():
                    found_files.append(match)
        
        # Sort and deduplicate
        found_files = sorted(set(found_files))
        
        print(f"📁 Found {len(found_files)} configuration files:")
        for file_path in found_files:
            # Use safe path display - show relative if possible, absolute otherwise
            try:
                rel_path = file_path.relative_to(self.project_root)
                print(f"   📄 {rel_path}")
            except ValueError:
                # Files outside project root (like Eclipse workspace) - show full path
                print(f"   📄 {file_path}")
        
        print()
        return found_files
    
    def analyze_project_properties(self, file_path):
        """Analyze projectProperties.json for line ending settings"""
        
        print(f"🔧 Analyzing: {file_path.name}")
        print("-" * 30)
        
        try:
            with open(file_path, 'r', encoding='utf-8') as f:
                data = json.load(f)
            
            # Look for line ending related settings
            line_ending_keys = [
                'lineEnding', 'line_ending', 'eol', 'newline',
                'crlf', 'lf', 'lineTerminator', 'endOfLine'
            ]
            
            found_settings = {}
            
            def search_dict(d, prefix=""):
                for key, value in d.items() if isinstance(d, dict) else []:
                    full_key = f"{prefix}.{key}" if prefix else key
                    
                    # Check if key relates to line endings
                    if any(le_key.lower() in key.lower() for le_key in line_ending_keys):
                        found_settings[full_key] = value
                    
                    # Recursively search nested objects
                    if isinstance(value, dict):
                        search_dict(value, full_key)
            
            search_dict(data)
            
            if found_settings:
                print("   ✅ Found line ending settings:")
                for key, value in found_settings.items():
                    print(f"      {key} = {value}")
            else:
                print("   ⚠️  No explicit line ending settings found")
                print("   💡 You might be able to add line ending configuration here")
            
            # Check for editor/IDE settings
            ide_keys = ['ide', 'editor', 'visualizer', 'workspace']
            ide_settings = {}
            
            def search_ide_settings(d, prefix=""):
                for key, value in d.items() if isinstance(d, dict) else []:
                    full_key = f"{prefix}.{key}" if prefix else key
                    
                    if any(ide_key.lower() in key.lower() for ide_key in ide_keys):
                        ide_settings[full_key] = value
                    
                    if isinstance(value, dict):
                        search_ide_settings(value, full_key)
            
            search_ide_settings(data)
            
            if ide_settings:
                print("   🔧 Found IDE/Editor settings:")
                for key, value in ide_settings.items():
                    print(f"      {key} = {value}")
        
        except Exception as e:
            print(f"   ❌ Error reading file: {e}")
        
        print()
    
    def analyze_headless_build_properties(self, file_path):
        """Analyze HeadlessBuild.properties for build settings"""
        
        print(f"🏗️  Analyzing: {file_path.name}")
        print("-" * 30)
        
        try:
            with open(file_path, 'r', encoding='utf-8') as f:
                content = f.read()
            
            # Look for line ending related properties
            line_ending_patterns = [
                r'.*line[._-]?ending.*',
                r'.*eol.*',
                r'.*crlf.*',
                r'.*newline.*',
                r'.*file[._-]?encoding.*'
            ]
            
            found_properties = []
            
            for line in content.split('\n'):
                line = line.strip()
                if '=' in line and not line.startswith('#'):
                    prop_name = line.split('=')[0].strip()
                    prop_value = line.split('=', 1)[1].strip()
                    
                    for pattern in line_ending_patterns:
                        if re.match(pattern, prop_name, re.IGNORECASE):
                            found_properties.append((prop_name, prop_value))
            
            if found_properties:
                print("   ✅ Found line ending related properties:")
                for prop_name, prop_value in found_properties:
                    print(f"      {prop_name} = {prop_value}")
            else:
                print("   ⚠️  No line ending properties found")
                print("   💡 You could add properties like:")
                print("      file.encoding=UTF-8")
                print("      line.separator=\\r\\n")
        
        except Exception as e:
            print(f"   ❌ Error reading file: {e}")
        
        print()
    
    def suggest_kony_line_ending_configuration(self):
        """Suggest Kony-specific configuration to fix line endings"""
        
        print("💡 KONY LINE ENDING CONFIGURATION SUGGESTIONS")
        print("=" * 60)
        print()
        
        print("🔧 1. KONY VISUALIZER IDE SETTINGS (MOST IMPORTANT):")
        print("   In Kony Visualizer IDE application:")
        print("   • Go to: Window → Preferences → General → Workspace")
        print("   • Set 'New text file line delimiter': Windows (CRLF)")
        print("   • Go to: Window → Preferences → General → Editors → Text Editors")
        print("   • Check 'Insert spaces for tabs' and set to Windows line endings")
        print("   • Apply and restart Kony Visualizer")
        print("   ")
        print("   Alternative locations in Kony IDE:")
        print("   • File → Preferences → Workspace (on some versions)")
        print("   • Tools → Options → Editor (on some versions)")
        print()
        
        print("📄 2. PROJECT PROPERTIES (projectProperties.json):")
        print("   Add these settings to your projectProperties.json:")
        print('   "editorSettings": {')
        print('       "lineEnding": "crlf",')
        print('       "insertFinalNewline": true,')
        print('       "trimTrailingWhitespace": true')
        print('   }')
        print()
        
        print("🏗️  3. HEADLESS BUILD (HeadlessBuild.properties):")
        print("   Add these properties:")
        print("   file.encoding=UTF-8")
        print("   line.separator=\\r\\n")
        print("   kony.line.ending=crlf")
        print()
        
        print("📝 4. EDITOR CONFIG (.editorconfig):")
        print("   Create .editorconfig file in project root:")
        print("   [*]")
        print("   end_of_line = crlf")
        print("   insert_final_newline = true")
        print("   trim_trailing_whitespace = true")
        print("   ")
        print("   [*.js]")
        print("   end_of_line = crlf")
        print()
        
        print("🎯 5. GIT ATTRIBUTES (.gitattributes):")
        print("   Create .gitattributes in project root:")
        print("   *.js text eol=crlf")
        print("   *.json text eol=crlf")
        print("   *.xml text eol=crlf")
        print("   *.properties text eol=crlf")
        print()
        
        print("⚡ 6. KONY INSTALLATION CONFIGURATION FILES:")
        print("   If you have access to Kony installation directory, you can edit:")
        print("   • KonyVisualizerEnterprise.ini or Visualizer.ini")
        print("   • Add: -Dfile.encoding=UTF-8")
        print("   • Add: -Dline.separator=\\r\\n")
        print()
        
        print("🚨 7. IMMEDIATE GIT FIX FOR CURRENT FILES:")
        print("   Run these Git commands (local only, safe for shared repos):")
        print("   git config --local core.autocrlf true")
        print("   git config --local core.eol crlf")
        print("   git config --local core.safecrlf false")
        print()
        
        print("🎉 RESULT:")
        print("   • Configure Kony IDE → Kony saves files with CRLF line endings")
        print("   • Configure Git locally → Handles existing LF→CRLF conversions")
        print("   • SourceTree stops showing false changes")
        print("   • Team members can apply same Kony IDE settings")
        print("   • Root cause solved at the source (Kony IDE)!")
    
    def create_backup(self, file_path):
        """Create a backup of a file before modification"""
        if not self.read_only:
            import datetime
            timestamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
            backup_path = file_path.with_suffix(f"{file_path.suffix}.backup_{timestamp}")
            
            try:
                import shutil
                shutil.copy2(file_path, backup_path)
                print(f"   💾 Backup created: {backup_path.name}")
                return backup_path
            except Exception as e:
                print(f"   ❌ Backup failed: {e}")
                return None
        return None
    
    def apply_project_properties_fix(self, file_path):
        """Apply line ending fix to projectProperties.json (with backup)"""
        
        if self.read_only:
            print("   🔒 READ-ONLY MODE: No changes will be made")
            print("   💡 To apply changes, run with --apply-fixes flag")
            return False
        
        print(f"🔧 Applying fixes to: {file_path.name}")
        
        # Create backup first
        backup_path = self.create_backup(file_path)
        if backup_path is None:
            print("   ❌ Cannot proceed without backup")
            return False
        
        try:
            with open(file_path, 'r', encoding='utf-8') as f:
                data = json.load(f)
            
            # Add editor settings if not present
            if 'editorSettings' not in data:
                data['editorSettings'] = {}
            
            # Apply line ending settings
            data['editorSettings'].update({
                'lineEnding': 'crlf',
                'insertFinalNewline': True,
                'trimTrailingWhitespace': True
            })
            
            # Write back with proper formatting
            with open(file_path, 'w', encoding='utf-8') as f:
                json.dump(data, f, indent=2, ensure_ascii=False)
            
            print("   ✅ Applied line ending configuration")
            print(f"   💾 Original backed up as: {backup_path.name}")
            return True
            
        except Exception as e:
            print(f"   ❌ Failed to apply fixes: {e}")
            # Restore from backup if possible
            if backup_path and backup_path.exists():
                import shutil
                shutil.copy2(backup_path, file_path)
                print("   🔄 Restored from backup")
            return False
    
    def run_analysis(self):
        """Run complete analysis of Kony project configuration"""
        
        mode_text = "READ-ONLY ANALYSIS" if self.read_only else "ANALYSIS & MODIFICATION"
        
        print("Kony Project Line Ending Configuration Finder")
        print("============================================")
        print(f"Mode: {mode_text}")
        print(f"Analyzing project at: {self.project_root.absolute()}")
        
        if self.read_only:
            print("🔒 SAFETY: This tool will NOT modify any files")
            print("   All analysis is read-only for your safety")
        else:
            print("⚠️  WARNING: This mode can modify files (with backups)")
        
        print()
        
        # Find configuration files
        config_files = self.find_kony_config_files()
        
        # Analyze specific files
        for file_path in config_files:
            if file_path.name == "projectProperties.json":
                self.analyze_project_properties(file_path)
                if not self.read_only:
                    response = input(f"   Apply line ending fix to {file_path.name}? (y/N): ")
                    if response.lower() in ['y', 'yes']:
                        self.apply_project_properties_fix(file_path)
            elif file_path.name == "HeadlessBuild.properties":
                self.analyze_headless_build_properties(file_path)
        
        # Provide suggestions
        self.suggest_kony_line_ending_configuration()

def main():
    """Main entry point for the script"""
    parser = argparse.ArgumentParser(
        description="Find and analyze Kony Visualizer line ending configuration",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Analyze current directory with auto-discovery
  python kony_config_finder.py
  
  # Use specific Kony installation path  
  python kony_config_finder.py --kony-path "D:\\KonyVisualizerEnterprise8.4.20.0\\Kony_Visualizer_Enterprise"
  
  # Enable modification mode (with safety backups)
  python kony_config_finder.py --apply-fixes --kony-path "D:\\KonyVisualizerEnterprise8.4.20.0\\Kony_Visualizer_Enterprise"
        """)
    
    parser.add_argument(
        'project_root', 
        nargs='?', 
        default='.', 
        help='Project root directory (default: current directory)'
    )
    
    parser.add_argument(
        '--kony-path', 
        dest='kony_installation',
        help='Path to Kony Visualizer installation directory'
    )
    
    parser.add_argument(
        '--apply-fixes', 
        action='store_true',
        help='Enable modification mode (creates backups automatically)'
    )
    
    parser.add_argument(
        '--read-only', 
        action='store_true',
        help='Force read-only mode (default behavior)'
    )
    
    args = parser.parse_args()
    
    print("Kony Line Ending Configuration Finder")
    print("=" * 40)
    print()
    
    # Determine read-only mode
    read_only = not args.apply_fixes or args.read_only
    
    if not os.path.exists(args.project_root):
        print(f"Error: Directory not found: {args.project_root}")
        return
        
    # Validate Kony installation path if provided
    if args.kony_installation and not os.path.exists(args.kony_installation):
        print(f"Error: Kony installation not found: {args.kony_installation}")
        return
    
    # Safety confirmation for modification mode
    if not read_only:
        print("⚠️  MODIFICATION MODE ENABLED")
        print("   Files may be changed (with automatic backups)")
        print()
        print("🚨 SAFETY CONFIRMATION:")
        print("   This will modify your Kony configuration files")
        print("   Automatic backups will be created with timestamps")
        response = input("   Continue with modifications? (y/N): ")
        if response.lower() not in ['y', 'yes']:
            print("   Switching to READ-ONLY mode for safety")
            read_only = True
    
    finder = KonyConfigFinder(args.project_root, args.kony_installation, read_only)
    finder.run_analysis()

if __name__ == "__main__":
    main()