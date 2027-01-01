### Comments
- `BUGFIX` known bugs in original (vanilla) code
- `CODEFIX` redundant or clumsy code in the original without a behavioural effect
- `/* */` block comments are things to be fixed/checked
- `FIX_ME` bad data

Code issues (incorrect code that still works)
- Critical sections should be constructors using `CCritSect`
- Some functions/structures have incorrect signing (signed/unsigned BYTE)
