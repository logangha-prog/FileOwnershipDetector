#!/usr/bin/env python3
"""
Safe Line Ending Analyzer - READ ONLY
Does NOT change anything in your repository or Git configuration.
Just analyzes and reports on line ending issues.
"""

import subprocess
import os
import re

class SafeLineEndingAnalyzer:
    def __init__(self):
        pass
        
    def run_git_command(self, command):
        """Run git command safely with error handling"""
        try:
            result = subprocess.run(command.split(), capture_output=True, text=True, check=True)
            return result.stdout.strip()
        except subprocess.CalledProcessError:
            return None

    def analyze_file_line_endings(self, filepath):
        """Analyze line endings in a specific file"""
        try:
            with open(filepath, 'rb') as f:
                content = f.read()
            
            crlf_count = content.count(b'\r\n')
            lf_count = content.count(b'\n') - crlf_count
            cr_count = content.count(b'\r') - crlf_count
            
            if crlf_count > 0 and lf_count > 0:
                return "MIXED", f"CRLF: {crlf_count}, LF: {lf_count}"
            elif crlf_count > 0:
                return "CRLF", f"Windows-style ({crlf_count} lines)"
            elif lf_count > 0:
                return "LF", f"Unix-style ({lf_count} lines)"
            else:
                return "NONE", "No line endings (empty/single line)"
                
        except Exception as e:
            return "ERROR", f"Cannot read file: {e}"

    def analyze_git_changes(self):
        """Analyze Git changes for line ending issues - READ ONLY"""
        
        print("🔍 Safe Line Ending Analyzer (READ-ONLY)")
        print("=" * 50)
        print("This tool DOES NOT change anything - it only analyzes and reports.")
        print()
        
        # Get Git status
        status_output = self.run_git_command("git status --porcelain")
        
        if not status_output:
            print("✅ No changed files found in Git.")
            return
        
        changed_files = []
        for line in status_output.split('\n'):
            if line.strip() and len(line) >= 3:
                status = line[:2]
                filepath = line[3:].strip()
                changed_files.append((status, filepath))
        
        print(f"📁 Found {len(changed_files)} changed files")
        print()
        
        # Analyze each file
        line_ending_issues = []
        real_changes = []
        
        for status, filepath in changed_files:
            if os.path.exists(filepath):
                line_type, details = self.analyze_file_line_endings(filepath)
                
                # Check if this is a Kony-generated file pattern
                is_kony_file = any(pattern in filepath.lower() for pattern in [
                    'controlleractions.js', '.webmeta/', 'studioactions/', 
                    '/modules/require/', 'headlessbuild.properties'
                ])
                
                file_info = {
                    'path': filepath,
                    'status': status,
                    'line_type': line_type,
                    'details': details,
                    'is_kony': is_kony_file
                }
                
                # Try to determine if this is likely just a line ending issue
                if line_type == "LF" and is_kony_file:
                    line_ending_issues.append(file_info)
                else:
                    real_changes.append(file_info)
        
        # Display results
        if line_ending_issues:
            print(f"⚠️  LIKELY LINE ENDING ISSUES ({len(line_ending_issues)} files):")
            print("   These files probably have LF→CRLF conversion issues:")
            for file_info in line_ending_issues:
                print(f"   [{file_info['status']}] {file_info['path']}")
                print(f"       {file_info['details']}")
            print()
            
        if real_changes:
            print(f"✅ LIKELY REAL CHANGES ({len(real_changes)} files):")
            for file_info in real_changes:
                kony_marker = "🔴 (Kony)" if file_info['is_kony'] else "🟢 (User)"
                print(f"   [{file_info['status']}] {file_info['path']} {kony_marker}")
                print(f"       {file_info['details']}")
            print()
        
        # Summary and recommendations
        print("=" * 50)
        print("📊 ANALYSIS SUMMARY:")
        print(f"  🟡 Likely line ending issues: {len(line_ending_issues)}")
        print(f"  ✅ Likely real content changes: {len(real_changes)}")
        
        if line_ending_issues:
            print()
            print("💡 RECOMMENDATIONS:")
            print("   The line ending issues are causing false 'changes' in SourceTree.")
            print()
            print("   SAFE local-only fixes (won't affect team):")
            print("   1. Configure your local Git:")
            print("      git config --local core.autocrlf true")
            print("      git config --local core.safecrlf false")
            print()
            print("   2. This will make Git handle LF↔CRLF conversions automatically")
            print("   3. SourceTree should stop showing these as changes")
            print("   4. No commits needed - purely local configuration")
        
        print()
        print("🛡️  SAFETY: This analysis changed nothing in your repository.")

def main():
    print("Safe Line Ending Analyzer")
    print("========================")
    print("READ-ONLY analysis - changes nothing")
    print()
    
    # Check if we're in a Git repository
    try:
        subprocess.run(['git', 'rev-parse', '--git-dir'], 
                      capture_output=True, check=True)
    except subprocess.CalledProcessError:
        print("❌ Error: Not in a Git repository")
        print("   Please run this from within your Git repository")
        return
    
    analyzer = SafeLineEndingAnalyzer()
    analyzer.analyze_git_changes()

if __name__ == "__main__":
    main()