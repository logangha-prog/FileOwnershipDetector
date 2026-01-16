#!/usr/bin/env python3
"""
Git Line Ending Configuration Helper for Shared Repositories

This script helps you configure Git line endings LOCALLY without affecting
the shared repository configuration that your team uses.
"""

import subprocess
import os
import sys

def run_git_command(command, capture_output=True):
    """Run a git command safely"""
    try:
        if capture_output:
            result = subprocess.run(command.split(), capture_output=True, text=True, check=True)
            return result.stdout.strip()
        else:
            subprocess.run(command.split(), check=True)
            return True
    except subprocess.CalledProcessError as e:
        print(f"Error running: {command}")
        if capture_output and e.stderr:
            print(f"Error: {e.stderr}")
        return None

def check_current_config():
    """Check current Git line ending configuration"""
    print("🔍 Current Git Line Ending Configuration:")
    print("=" * 50)
    
    configs = [
        ('core.autocrlf', 'Auto convert LF ↔ CRLF'),
        ('core.eol', 'End of line style'), 
        ('core.safecrlf', 'Safety check for conversions')
    ]
    
    for config, description in configs:
        value = run_git_command(f"git config {config}")
        if value is None:
            value = "(not set)"
        print(f"  {config:15} = {value:10} - {description}")
    
    print()

def configure_local_line_endings():
    """Configure line endings for local user only"""
    print("🔧 Configuring Local Git Line Ending Settings...")
    print("=" * 50)
    
    commands = [
        ("git config --local core.autocrlf true", 
         "Convert LF to CRLF on checkout, CRLF to LF on commit"),
        ("git config --local core.safecrlf warn", 
         "Warn about potentially problematic conversions"),
        ("git config --local core.eol crlf", 
         "Use CRLF line endings in working directory")
    ]
    
    success_count = 0
    for command, description in commands:
        print(f"⚙️  {description}")
        print(f"   Running: {command}")
        
        if run_git_command(command, capture_output=False):
            print("   ✅ Success")
            success_count += 1
        else:
            print("   ❌ Failed")
        print()
    
    if success_count == len(commands):
        print("🎉 All configurations applied successfully!")
        return True
    else:
        print(f"⚠️  {len(commands) - success_count} configurations failed.")
        return False

def create_local_gitattributes():
    """Create .git/info/attributes for local-only rules"""
    
    gitattributes_content = """# Local Git attributes (affects only your local repository)
# This file is in .git/info/attributes so it won't be shared with the team

# Text files - normalize line endings
*.js text
*.json text
*.xml text
*.html text
*.css text
*.md text
*.txt text
*.properties text

# Kony-specific files - handle line endings
controllers/**/*ControllerActions.js text
userwidgets/**/modules/require/*ControllerActions.js text
studioactions/*.json text
.webmeta/* text

# Binary files - leave untouched
*.jar binary
*.zip binary
*.aar binary
*.png binary
*.jpg binary
*.jpeg binary
*.gif binary
"""

    attributes_path = ".git/info/attributes"
    
    print(f"📝 Creating local Git attributes file: {attributes_path}")
    
    try:
        # Ensure the directory exists
        os.makedirs(".git/info", exist_ok=True)
        
        with open(attributes_path, 'w', encoding='utf-8') as f:
            f.write(gitattributes_content)
        
        print("✅ Local Git attributes file created successfully!")
        print("   This file affects only YOUR repository and won't be shared.")
        return True
        
    except Exception as e:
        print(f"❌ Failed to create attributes file: {e}")
        return False

def normalize_existing_files():
    """Configure Git to handle line endings without changing repository"""
    print("🔄 Configuring Git for Proper Line Ending Handling...")
    print("=" * 50)
    
    print("This will:")
    print("  1. Configure Git to handle line endings automatically")
    print("  2. Make SourceTree stop showing false LF/CRLF changes")
    print("  3. NOT commit anything to the shared repository")
    print("  4. Only affect your local Git behavior")
    print()
    
    response = input("Continue with local configuration? (y/N): ").strip().lower()
    
    if response not in ['y', 'yes']:
        print("Configuration cancelled.")
        return False
    
    print("🔄 Applying local Git configuration...")
    
    # Configure Git to handle line ending conversion automatically
    commands = [
        ("git config --local core.autocrlf true", 
         "Auto-convert line endings (LF in repo, CRLF in working dir)"),
        ("git config --local core.safecrlf false", 
         "Don't warn about line ending conversions"),
        ("git config --local diff.algorithm patience",
         "Use better diff algorithm for line ending changes")
    ]
    
    success_count = 0
    for command, description in commands:
        print(f"⚙️  {description}")
        if run_git_command(command, capture_output=False):
            print("   ✅ Applied")
            success_count += 1
        else:
            print("   ❌ Failed")
    
    if success_count == len(commands):
        print("\n🎉 Configuration applied successfully!")
        print("\n💡 IMPORTANT: No files were changed or committed!")
        print("   - Git will now handle line endings automatically")
        print("   - SourceTree should stop showing false LF/CRLF changes")
        print("   - Your working files remain untouched")
        print("   - Nothing was added to the shared repository")
        return True
    else:
        print(f"\n⚠️  Some configurations failed.")
        return False

def main():
    print("Git Line Ending Configuration Helper")
    print("====================================")
    print("Safe for shared repositories - configures only YOUR local Git settings")
    print()
    
    # Check if we're in a Git repository
    if not run_git_command("git rev-parse --git-dir"):
        print("❌ Error: Not in a Git repository")
        print("   Please run this script from within your Git repository")
        return
    
    if len(sys.argv) > 1:
        command = sys.argv[1]
        
        if command == "--check":
            check_current_config()
        elif command == "--configure":
            check_current_config()
            if configure_local_line_endings():
                create_local_gitattributes()
        elif command == "--normalize":
            normalize_existing_files()
        elif command == "--all":
            check_current_config()
            if configure_local_line_endings():
                if create_local_gitattributes():
                    normalize_existing_files()
        else:
            print(f"Unknown command: {command}")
            show_usage()
    else:
        show_usage()

def show_usage():
    print("Usage:")
    print("  python git_line_ending_helper.py --check      # Check current settings")
    print("  python git_line_ending_helper.py --configure  # Configure line endings")
    print("  python git_line_ending_helper.py --normalize  # Normalize existing files")
    print("  python git_line_ending_helper.py --all        # Do everything")
    print()
    print("This tool configures Git line endings LOCALLY without affecting your team.")

if __name__ == "__main__":
    main()