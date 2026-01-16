#!/usr/bin/env python3
"""
Personal Line Ending Filter for Shared Kony Projects

This tool helps you identify REAL changes vs line-ending-only changes
in a shared repository without modifying the global Git configuration.
"""

import subprocess
import sys
import os
import re
from pathlib import Path

class PersonalLineEndingFilter:
    def __init__(self):
        self.kony_file_patterns = [
            r'.*ControllerActions\.js$',
            r'\.webmeta/.*', 
            r'studioactions/.*',
            r'.*/modules/require/.*',
            r'HeadlessBuild\.properties$',
            r'projectProperties\.json$',
            r'konyplugins\.xml$',
            r'nativeapi\.json$',
            r'splashscreenproperties\.json$'
        ]

    def get_git_status(self):
        """Get Git status without triggering line ending conversions"""
        try:
            # Use --porcelain to get machine-readable output
            result = subprocess.run(['git', 'status', '--porcelain'], 
                                 capture_output=True, text=True, check=True)
            
            files = []
            for line in result.stdout.strip().split('\n'):
                if line.strip():
                    status = line[:2]
                    filepath = line[3:].strip()
                    files.append((status, filepath))
            
            return files
        except subprocess.CalledProcessError:
            print("Error: Not in a git repository")
            return []

    def analyze_file_content_changes(self, filepath):
        """Check if file has real content changes or just line endings"""
        try:
            # Get the file content from Git index (staged version)
            result_index = subprocess.run(['git', 'show', f':{filepath}'], 
                                        capture_output=True, text=True)
            
            # Get current working directory version
            if os.path.exists(filepath):
                with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
                    current_content = f.read()
            else:
                return "FILE_DELETED", True  # File deletion is a real change
                
            if result_index.returncode != 0:
                return "NEW_FILE", True  # New file is a real change
                
            index_content = result_index.stdout
            
            # Normalize line endings for comparison
            def normalize_line_endings(text):
                return text.replace('\r\n', '\n').replace('\r', '\n')
            
            normalized_index = normalize_line_endings(index_content)
            normalized_current = normalize_line_endings(current_content)
            
            if normalized_index == normalized_current:
                return "LINE_ENDINGS_ONLY", False
            else:
                return "REAL_CONTENT_CHANGE", True
                
        except Exception as e:
            return f"ERROR: {str(e)}", True

    def is_likely_user_file(self, filepath):
        """Check if this is a file type likely to be manually edited"""
        user_file_patterns = [
            r'.*\.md$', r'.*\.txt$', r'.*README.*', r'.*\.gitignore$',
            r'.*\.yml$', r'.*\.yaml$', r'.*\.json$', r'.*\.xml$',
            r'.*\.html$', r'.*\.css$', r'.*\.scss$'
        ]
        
        filepath_lower = filepath.lower()
        
        # Check if it matches user-likely patterns
        for pattern in user_file_patterns:
            if re.match(pattern, filepath_lower):
                return True
                
        # Check if it's NOT a known Kony pattern
        for pattern in self.kony_file_patterns:
            if re.match(pattern, filepath_lower):
                return False
                
        return None  # Unknown

    def analyze_changes(self):
        """Analyze all changed files and categorize them"""
        changed_files = self.get_git_status()
        
        if not changed_files:
            print("No changed files found.")
            return
            
        print("Git Line Ending & Content Analysis")
        print("=" * 50)
        print()
        
        real_changes = []
        line_ending_only = []
        kony_files = []
        user_likely_files = []
        
        for status, filepath in changed_files:
            change_type, is_real_change = self.analyze_file_content_changes(filepath)
            is_user_file = self.is_likely_user_file(filepath)
            
            file_info = {
                'path': filepath,
                'status': status,
                'change_type': change_type,
                'is_real_change': is_real_change,
                'is_user_file': is_user_file
            }
            
            if not is_real_change:
                line_ending_only.append(file_info)
            else:
                real_changes.append(file_info)
                
                if is_user_file is True:
                    user_likely_files.append(file_info)
                elif is_user_file is False:
                    kony_files.append(file_info)

        # Display results
        if line_ending_only:
            print(f"🟡 LINE ENDING CHANGES ONLY ({len(line_ending_only)} files):")
            print("   These are NOT real changes - just LF/CRLF differences")
            for file_info in line_ending_only:
                print(f"   [{file_info['status']}] {file_info['path']}")
            print()

        if user_likely_files:
            print(f"🟢 LIKELY YOUR REAL CHANGES ({len(user_likely_files)} files):")
            for file_info in user_likely_files:
                print(f"   [{file_info['status']}] {file_info['path']} ({file_info['change_type']})")
            print()

        if kony_files:
            print(f"🔴 LIKELY KONY-GENERATED CHANGES ({len(kony_files)} files):")
            for file_info in kony_files:
                print(f"   [{file_info['status']}] {file_info['path']} ({file_info['change_type']})")
            print()

        other_real_changes = [f for f in real_changes if f not in user_likely_files and f not in kony_files]
        if other_real_changes:
            print(f"❓ OTHER REAL CHANGES ({len(other_real_changes)} files):")
            for file_info in other_real_changes:
                print(f"   [{file_info['status']}] {file_info['path']} ({file_info['change_type']})")
            print()

        # Summary and recommendations
        print("=" * 50)
        print("SUMMARY:")
        print(f"  📁 Total files: {len(changed_files)}")
        print(f"  🟡 Line ending only: {len(line_ending_only)}")
        print(f"  🟢 Your likely changes: {len(user_likely_files)}")
        print(f"  🔴 Kony-generated: {len(kony_files)}")
        print(f"  ❓ Other changes: {len(other_real_changes)}")
        print()
        
        if line_ending_only:
            print("💡 TIP: Line ending changes can be ignored - they're not real content changes.")
            print("   SourceTree shows them as changes, but they won't affect functionality.")
            print()
            
        if user_likely_files:
            print("🎯 RECOMMENDED FOR COMMIT:")
            for file_info in user_likely_files:
                print(f"   git add \"{file_info['path']}\"")
            print("   git commit -m \"Your commit message\"")

    def create_gitattributes_suggestion(self):
        """Suggest .gitattributes content to help with line endings"""
        gitattributes_content = """# Git attributes for Kony project line ending handling
# Add this to .gitattributes file (but coordinate with team first!)

# Text files should use platform-appropriate line endings
*.js text
*.json text  
*.xml text
*.html text
*.css text
*.md text
*.txt text

# Kony-specific files - let Git handle line endings automatically
controllers/**/*ControllerActions.js text
userwidgets/**/modules/require/*ControllerActions.js text
.webmeta/* text
studioactions/* text

# Binary files - don't touch line endings
*.jar binary
*.zip binary  
*.aar binary
*.png binary
*.jpg binary
*.jpeg binary
*.gif binary"""

        print("OPTIONAL: .gitattributes file suggestion")
        print("=" * 40)
        print("(This would help the whole team, but needs coordination)")
        print()
        print(gitattributes_content)
        print()
        print("To use this:")
        print("1. Discuss with your team first!")
        print("2. Create .gitattributes file in repository root")
        print("3. Add this content to the file")
        print("4. Commit the .gitattributes file")

def main():
    if len(sys.argv) > 1 and sys.argv[1] == '--suggest-gitattributes':
        PersonalLineEndingFilter().create_gitattributes_suggestion()
    else:
        PersonalLineEndingFilter().analyze_changes()

if __name__ == "__main__":
    main()