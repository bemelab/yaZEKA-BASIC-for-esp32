# yaZEKA BASIC User Guide

ESP32 · v1.21 · development build

[Serial transfer guide and verification commands](DARAGUT_PROTOCOL.md)
[BASIC example files](examples/README.md)


## Contents

- [First session](#s1)
- [Console and editing](#s2)
- [Variables and input/output](#s3)
- [Decisions and subroutines](#s4)
- [Loops and arrays](#s5)
- [Operators and constants](#s6)
- [Numbers and rounding](#s7)
- [Powers and logarithms](#s8)
- [Angle modes and trigonometry](#s9)
- [Inverse and hyperbolic functions](#s10)
- [Degree functions](#s11)
- [Reading and searching text](#s12)
- [Creating and converting text](#s13)
- [Random numbers and time](#s14)
- [Limits and troubleshooting](#s15)
- [Quick reference](#s16)
- [Alphabetical index](#s17)

<a id="s1"></a>

## 1. First session

Connect the ESP32 by USB. Open its serial port at 9600 baud, 8 data bits, no parity, 1 stop bit. Select a CR, LF or CR+LF line ending. Wait for Ready. before entering the first command.

### Try a calculation

~~~basic
PREC 2
PRINT 2+3*4
PRINT "Area = ";PI*3^2
~~~

The two PRINT lines produce 14.00 and Area = 28.27. Use a dot for decimals. The semicolon puts both items on the same line without inserting a space.

### Store and run a program

> NEW clears the listing, variables and arrays. Copy any work you need with LIST before running an example. Store a copy on the computer before disconnecting power.

~~~basic
NEW
10 PREC 0
20 FOR I=1 TO 4
30 PRINT I;" -> ";I^2
40 NEXT I
50 END
LIST
RUN
~~~

The four results are 1 -> 1, 2 -> 4, 3 -> 9 and 4 -> 16. Replace line 30 with the line below, then run again to print cubes.

~~~basic
30 PRINT I;" -> ";I^3
RUN
~~~

Examples use ASCII in BASIC source. Enter one line at a time. In the reference tables, type PRINT before a function example. Numeric results are shortened for readability.


<a id="s2"></a>

## 2. Console and editing

A positive line number followed by a space stores code. An unnumbered command runs immediately. The console also evaluates numeric expressions. Use PRINT to avoid confusing a leading integer with a line number.

### Console only

| Command | Usage |
|---|---|
| `HELP` | Show the built-in summary of the language. |
| `LIST [range]` | Print stored lines in ascending order. See [editing and storage](#extensions). |
| `RUN` | Start at the first line. Reset control stacks. Existing variable values and arrays survive until reassigned or cleared. |
| `BREAK` | Stop execution or cancel INPUT. Enter BREAK alone. Execution cannot be resumed at the interrupted line. |
| `NEW` | Clear the program, data and caches. Use BREAK first if running. Angle mode and display precision persist. |
| `HEAP` | ESP32 only. Show total free bytes and the largest contiguous block. One allocation must fit in a single block. |

### Editing rules

| Input | Usage |
|---|---|
| `20 PRINT 7` | Insert line 20 or replace it completely. |
| `20` | Delete line 20. Use LIST to verify. |
| `10 A=2:PRINT A` | A colon separates statements in a stored line. |
| `10 A=2\20 PRINT A` | An unquoted backslash separates pasted input lines. |
| `10 REM note` | Ignore the rest of the line, including colons. |
| `20 X=3 ' note` | An apostrophe starts a comment outside quotes. |

Use spaces after keywords. Keywords and variable names ignore case. Preserve spaces inside quoted strings. Edit only when stopped.


<a id="s3"></a>

## 3. Variables and input/output

Start names with a letter and use up to eight letters or digits. Append $ for text. A and A$ are separate. New numeric variables start at zero and new strings are empty. Avoid command names. Numeric function names, PI, E, AND, OR and XOR are reserved.

### Console and program

| Syntax | Usage |
|---|---|
| `LET X=2+3` | Assign a number. LET is optional. For example, LET TOTAL=QTY*PRICE. |
| `S$="A"+"B"` | Join strings with +. Convert numbers using STR$ first. |
| `PRINT` | Print a blank line. |
| `PRINT X;"/";Y` | Print several items. A final semicolon suppresses the newline. |
| `PREC n` | Display 0 to 15 decimal places. Startup value 6. Stored values keep their precision. Very large values can use scientific notation. |

### INPUT in a program

~~~basic
NEW
10 INPUT "Name? ";N$
20 INPUT "Radius? ";R
30 IF R<0 THEN PRINT "Try again":GOTO 20
40 PREC 2
50 PRINT N$;" / ";PI*R^2
60 END
RUN
~~~

Enter Ada and then 2+1. The last line prints Ada / 28.27. INPUT X uses the default ? prompt. Each INPUT reads one variable. Numeric input accepts an expression. String input takes the whole reply without surrounding quotes.

> While INPUT is waiting, BREAK cancels the program. Other text is treated as an answer. A blank numeric reply keeps waiting.


<a id="s4"></a>

## 4. Decisions and subroutines

Use these statements in numbered lines. Zero is false. Any nonzero number is true. Use numeric comparisons, including LEN or INSTR for decisions about strings.

| Syntax | Usage |
|---|---|
| `IF X>0 THEN PRINT X` | Execute the action only if the test is true. The selected branch includes subsequent colon-separated statements on this line. |
| `IF X=0 THEN 50 ELSE 80` | Choose one branch. Each branch can be a statement sequence or a literal line number. Put nested IF tests on separate numbered lines. |
| `GOTO 100` | Jump to an existing line number without saving a return point. |
| `GOSUB 100` | Call a subroutine. Variables are shared. Up to 32 calls can be active. |
| `RETURN` | Resume after the corresponding GOSUB, even on the same line. |
| `END` | Stop the program. Place it before subroutine definitions to prevent accidental entry. |

### Example · price calculation

~~~basic
NEW
10 PREC 2
20 QTY=12:PRICE=5
30 GOSUB 100:PRINT "Total = ";TOTAL
40 END
100 TOTAL=QTY*PRICE
110 IF QTY>=10 THEN TOTAL=TOTAL*0.9
120 RETURN
RUN
~~~

The result is Total = 54.00. Line 30 continues after RETURN. Try QTY=5 on line 20 to obtain 25.00.


<a id="s5"></a>

## 5. Loops and arrays

| Syntax | Usage |
|---|---|
| `FOR I=a TO b STEP s` | Count from a toward b. STEP defaults to 1. A negative step counts down. Zero is an error. An unreachable range is skipped. |
| `NEXT I` | Advance the innermost FOR. NEXT alone uses its counter. Use a different name for every active loop. |
| `WHILE I<=4` | Check before each iteration. A false first test skips the body. |
| `WEND` | Return to WHILE. Change the tested value to allow termination. |
| `DIM A(n)` | Create or reset a numeric array with indices 0 through n. DIM also works at the console. |
| `DIM B(2,3)` | Two dimensions. This allocates 3 × 4 = 12 cells. |
| `DIM C(1,2,3)` | Three dimensions. This allocates 2 × 3 × 4 = 24 cells. |

Declare positive integer bounds and use nonnegative integer indices. One-dimensional writes can create or grow an array automatically. Declare larger ranks with DIM first. A repeated DIM discards the old contents on success.

### Fill in reverse and sum the squares

~~~basic
NEW
10 PREC 0
20 DIM A(4)
30 FOR COUNT=4 TO 1 STEP -1
40 A(COUNT)=COUNT^2
50 NEXT COUNT
60 I=1:TOTAL=0
70 WHILE I<=4
80 TOTAL=TOTAL+A(I):I=I+1
90 WEND
100 PRINT TOTAL
RUN
~~~

Result 30. Each loop type has its own stack of 32 levels.


<a id="s6"></a>

## 6. Operators and constants

The table runs from highest to lowest priority. Parentheses override the order. Write multiplication explicitly. Numeric input uses a decimal point. For a power of ten, use 10^5 instead of 1E5.

| Operator | Usage |
|---|---|
| `( )` | Group an expression. (2+3)*4 gives 20. |
| `^   -X   +X` | Powers group from the right. 2^3^2 gives 512. -2^2 gives -4. (-2)^2 gives 4. |
| `*   /   %` | Multiply, divide, take the remainder. 7%3 gives 1. A zero divisor is invalid for both / and %. |
| `+   -` | Add and subtract. In string expressions + concatenates text. |
| `=   <>   !=` | Equality and two ways of writing inequality. PRINT 3<>4 returns 1. |
| `<   >   <=   >=` | Compare numbers. Comparisons share the same priority and return 1 or 0. |
| `AND   OR   XOR` | Same priority, evaluated left to right. Both true, at least one true, exactly one true, respectively. Both operands are evaluated. |

### Constants and negation

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `PI` | Pi, the ratio of circumference to diameter. | `PI` | `3.141593` |
| `E` | Base of natural logarithms. | `E` | `2.718282` |
| `NOT(x)` | 1 for zero, otherwise 0. | `NOT(0)` | `1` |

> Use PRINT X=3 to compare. X=3 alone assigns a value. For rounded measurements compare ABS(X-Y)<0.000001. Guard a division with an IF statement because AND does not skip its second operand.


<a id="s7"></a>

## 7. Numbers and rounding

In these tables x and y are numeric expressions. An example such as ABS(-5) is entered as PRINT ABS(-5). Set PREC 6 for the displayed approximations. The stored number keeps double precision.

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `ABS(x)` | Absolute value. | `ABS(-5)` | `5` |
| `SGN(x)` | Sign of x, either -1, 0 or 1. | `SGN(-8)` | `-1` |
| `INT(x)` | Drop the fractional part toward zero. | `INT(-2.8)` | `-2` |
| `FIX(x)` | Truncate toward zero, same as INT. | `FIX(-2.8)` | `-2` |
| `FRAC(x)` | Signed fractional part, x minus FIX(x). | `FRAC(-2.75)` | `-0.75` |
| `FLOOR(x)` | Largest integer at most x. | `FLOOR(-2.8)` | `-3` |
| `CEIL(x)` | Smallest integer at least x. | `CEIL(-2.8)` | `-2` |
| `ROUND(x)` | Nearest integer. Ties go away from zero. | `ROUND(-2.5)` | `-3` |
| `MIN(x,y)` | Smaller of two numbers. | `MIN(5,9)` | `5` |
| `MAX(x,y)` | Larger of two numbers. | `MAX(5,9)` | `9` |

### Round to two places

~~~basic
PREC 6
X=12.346
PRINT ROUND(X*100)/100
PRINT X
~~~

The two outputs are 12.350000 and 12.346000. ROUND creates a new numeric result. PREC changes how PRINT displays it.


<a id="s8"></a>

## 8. Powers and logarithms

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `SQRT(x)` | Square root for x ≥ 0. | `SQRT(81)` | `9` |
| `SQR(x)` | Another name for SQRT. Use x^2 to square. | `SQR(25)` | `5` |
| `POW(x,y)` | x raised to y, like x^y. | `POW(2,8)` | `256` |
| `HYPOT(x,y)` | Length of the vector (x,y). | `HYPOT(3,4)` | `5` |
| `FACT(n)` | Factorial. Use integers from 0 to 170. Fractional inputs are truncated first. | `FACT(5)` | `120` |
| `EXP(x)` | Natural exponential, E raised to x. | `EXP(1)` | `2.718282` |
| `LN(x)` | Natural logarithm for x > 0. | `LN(E)` | `1` |
| `LOG(x)` | Base 10 logarithm for x > 0. | `LOG(1000)` | `3` |
| `LOG2(x)` | Base 2 logarithm for x > 0. | `LOG2(32)` | `5` |

### Example · compound growth

~~~basic
NEW
10 START=100:RATE=0.05
20 PREC 2
30 FOR YEAR=1 TO 3
40 PRINT START*POW(1+RATE,YEAR)
50 NEXT YEAR
RUN
~~~

The first two values are 105.00 and 110.25. Change RATE or YEAR's upper bound to explore other cases.

> Negative square roots, logarithms of zero and results outside the finite numeric range stop the current calculation. Use parentheses around negative bases.


<a id="s9"></a>

## 9. Angle modes and trigonometry

RAD and DEG alone are commands for the console or a program. RAD selects radians, the startup mode. DEG selects degrees. The functions RAD(x) and DEG(x) convert a value without changing the mode. The examples below assume RAD.

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `RAD(x)` | Degrees to radians. | `RAD(180)` | `3.141593` |
| `DEG(x)` | Radians to degrees. | `DEG(PI/2)` | `90` |
| `SIN(x)` | Sine. | `SIN(PI/2)` | `1` |
| `COS(x)` | Cosine. | `COS(0)` | `1` |
| `TAN(x)` | Tangent. | `TAN(PI/4)` | `1` |
| `SEC(x)` | Secant, 1 / COS(x). | `SEC(0)` | `1` |
| `CSC(x)` | Cosecant, 1 / SIN(x). | `CSC(PI/2)` | `1` |
| `COT(x)` | Cotangent, COS(x) / SIN(x). | `COT(PI/4)` | `1` |

### Changing the mode

~~~basic
PREC 6
DEG
PRINT SIN(30)
RAD
PRINT SIN(PI/6)
~~~

Both lines print 0.500000. A conversion inside SIN is only appropriate when its result matches the active mode.

> TAN and SEC are undefined at 90° plus multiples of 180°. CSC and COT are undefined at multiples of 180°. In RAD the corresponding intervals are PI/2 and PI.


<a id="s10"></a>

## 10. Inverse and hyperbolic functions

Inverse circular functions return angles in the selected unit. The examples use RAD. In ATAN2, y is the first argument and x the second. This preserves the quadrant.

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `ASIN(x)` | Inverse sine, -1 ≤ x ≤ 1. | `ASIN(1)` | `1.570796` |
| `ACOS(x)` | Inverse cosine, -1 ≤ x ≤ 1. | `ACOS(0)` | `1.570796` |
| `ATAN(x)` | Inverse tangent. | `ATAN(1)` | `0.785398` |
| `ATN(x)` | Alias for ATAN. | `ATN(1)` | `0.785398` |
| `ATAN2(y,x)` | Direction of vector (x,y). | `ATAN2(1,-1)` | `2.356194` |
| `ASEC(x)` | ACOS(1/x), ABS(x) ≥ 1. | `ASEC(2)` | `1.047198` |
| `ACSC(x)` | ASIN(1/x), ABS(x) ≥ 1. | `ACSC(2)` | `0.523599` |
| `ACOT(x)` | ATAN(1/x). Zero gives a right angle. | `ACOT(0)` | `1.570796` |

### Hyperbolic functions ignore angle mode

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `SINH(x)` | Hyperbolic sine. | `SINH(1)` | `1.175201` |
| `COSH(x)` | Hyperbolic cosine. | `COSH(1)` | `1.543081` |
| `TANH(x)` | Hyperbolic tangent. | `TANH(1)` | `0.761594` |
| `ASINH(x)` | Inverse hyperbolic sine. | `ASINH(1)` | `0.881374` |
| `ACOSH(x)` | Inverse hyperbolic cosine, x ≥ 1. | `ACOSH(1)` | `0` |
| `ATANH(x)` | Inverse hyperbolic tangent, -1 < x < 1. | `ATANH(0.5)` | `0.549306` |


<a id="s11"></a>

## 11. Degree functions

The D suffix in these functions fixes the angle unit to degrees. You can call them in either mode. Inverse functions return degrees.

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `SIND(x)` | Sine of x degrees. | `SIND(30)` | `0.5` |
| `COSD(x)` | Cosine of x degrees. | `COSD(60)` | `0.5` |
| `TAND(x)` | Tangent of x degrees. | `TAND(45)` | `1` |
| `SECD(x)` | Reciprocal cosine. | `SECD(60)` | `2` |
| `CSCD(x)` | Reciprocal sine. | `CSCD(30)` | `2` |
| `COTD(x)` | Cotangent of x degrees. | `COTD(45)` | `1` |
| `ASIND(x)` | Inverse sine, -1 ≤ x ≤ 1. | `ASIND(0.5)` | `30` |
| `ACOSD(x)` | Inverse cosine, -1 ≤ x ≤ 1. | `ACOSD(0.5)` | `60` |
| `ATAND(x)` | Inverse tangent. | `ATAND(1)` | `45` |
| `ATAN2D(y,x)` | Direction in degrees. | `ATAN2D(1,-1)` | `135` |
| `ASECD(x)` | ACOSD(1/x), ABS(x) ≥ 1. | `ASECD(2)` | `60` |
| `ACSCD(x)` | ASIND(1/x), ABS(x) ≥ 1. | `ACSCD(2)` | `30` |
| `ACOTD(x)` | ATAND(1/x). Zero gives 90°. | `ACOTD(0)` | `90` |

### Convert a point to a distance and heading

~~~basic
X=-3
Y=4
PRINT HYPOT(X,Y)
PRINT ATAN2D(Y,X)
~~~

The distance is 5 and the direction is approximately 126.87°.


<a id="s12"></a>

## 12. Reading and searching text

Strings use double quotes. Positions start at 1. Array indices start at 0. Use ASCII for serial examples. Positions and lengths count bytes. Text comparison in INSTR is case-sensitive.

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `LEN(s$)` | Length in bytes. | `LEN("BASIC")` | `5` |
| `LEFT$(s$,n)` | First n characters. | `LEFT$("BASIC",2)` | `BA` |
| `RIGHT$(s$,n)` | Last n characters. | `RIGHT$("BASIC",2)` | `IC` |
| `MID$(s$,p,n)` | Take n characters at p. Omit n for the remaining text. | `MID$("BASIC",2,3)` | `ASI` |
| `INSTR(s$,q$)` | Position of first match, 0 if missing. | `INSTR("BASIC","SI")` | `3` |
| `INSTR(p,s$,q$)` | Search from position p. | `INSTR(2,"ABA","A")` | `3` |
| `UPPER$(s$)` | Convert letters to uppercase. | `UPPER$("Abc")` | `ABC` |
| `LOWER$(s$)` | Convert letters to lowercase. | `LOWER$("Abc")` | `abc` |

Lengths beyond the available characters return the available portion. MID$ returns an empty string when the start lies beyond the end. Use a zero or positive length.

### Example · split a key and value

~~~basic
NEW
10 S$="TEMP=24.5"
20 P=INSTR(S$,"=")
30 IF P=0 THEN END
40 PRINT LEFT$(S$,P-1)
50 PRINT VAL(MID$(S$,P+1))
RUN
~~~

The output is TEMP followed by the number 24.5.


<a id="s13"></a>

## 13. Creating and converting text

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `ASC(s$)` | Code of first byte. Empty text gives 0. | `ASC("A")` | `65` |
| `CHR$(n)` | Character with code 0 to 255. Outside the range gives empty text. | `CHR$(65)` | `A` |
| `STR$(x)` | Convert a number to text. Small integers have no decimal point. Other values normally use six decimal places. | `STR$(42)` | `42` |
| `VAL(s$)` | Read the leading numeric portion. Invalid initial text usually gives 0. | `VAL("12.5kg")` | `12.5` |
| `STRING$(n,s$)` | Repeat the first byte n times. | `STRING$(3,"AB")` | `AAA` |
| `STRING$(n,k)` | Repeat character code k. | `STRING$(3,42)` | `***` |
| `SPACE$(n)` | Create n spaces. | `LEN(SPACE$(4))` | `4` |
| `HEX$(n)` | Convert an integer to base 16 text. | `HEX$(16)` | `10` |
| `BIN$(n)` | Convert an integer to base 2 text. | `BIN$(10)` | `1010` |

### Example · build a label

~~~basic
N=7
S$="Unit "+STR$(N)
PRINT S$;SPACE$(2);STRING$(4,"*")
~~~

The line reads Unit 7  **** with two spaces before the stars. For a literal quotation mark use CHR$(34). Text arguments that specify lengths or positions are truncated to integers.

> A single string may contain up to 255 bytes, including the result of a concatenation. VAL is a converter. Validate user input separately when the entire string must be numeric.


<a id="s14"></a>

## 14. Random numbers and time

| Syntax | Usage |
|---|---|
| `RANDOMIZE` | Seed the generator from the ESP32 random source. Use at the console or in a program. |
| `RANDOMIZE n` | Supply an integer seed from 0 to 4294967295. Use a positive seed for repeatability tests and verify on the target board. |

| Function / name | Usage | Example | Result |
|---|---|---|---|
| `RND(x)` | For positive x, a random multiple of x/10000 from 0 up to, but excluding, x. | `RND(1)` | `0 ≤ r < 1` |
| `MILLIS()` | Milliseconds since board startup. MILLIS also works without parentheses. | `MILLIS()` | `ms` |

### Example · throw a die five times

~~~basic
NEW
10 RANDOMIZE
20 PREC 0
30 FOR I=1 TO 5
40 PRINT 1+INT(RND(6))
50 NEXT I
RUN
~~~

Each result is an integer from 1 to 6. The same face can occur more than once.

### Example · time a loop

~~~basic
NEW
10 A=0:T=MILLIS
20 FOR I=1 TO 10000
30 A=A+1
40 NEXT I
50 D=MILLIS-T
60 PRINT "Count = ";A;"  ms = ";D
RUN
~~~

The count must be 10000. Record the end time before printing. Serial output inside the loop changes the measured duration. On ESP32 the millisecond counter wraps after about 49.7 days.


<a id="s15"></a>

## 15. Limits and troubleshooting

| Resource | Usage |
|---|---|
| `1000` | Maximum stored lines, subject to free heap. Use positive line numbers up to 2147483647. Leave gaps for editing. |
| `512` | Maximum serial input bytes per physical line, including the line number and pasted separators. |
| `100` | Variable slots shared by numeric variables, strings, arrays and counters. A variable name may have eight characters plus $. |
| `3` | Maximum numeric array rank. Data alone needs 8 bytes per cell. Available contiguous memory limits actual size. |
| `32 + 32 + 32` | Independent limits for active FOR, WHILE and GOSUB frames. Attempting a 33rd active level of one type stops the program. |
| `255 / 6` | String bytes and maximum string evaluation depth. Nested calls can consume more than one depth level. |
| `100 / 100` | Operator and numeric operand stack capacities. Split long expressions into intermediate assignments. |

### When a program stops

| Message | Usage |
|---|---|
| `Undefined line` | Check the destination with LIST. |
| `Invalid expression` | Check parentheses, operators and argument counts. |
| `Division by zero` | Check the second operand of / or %. |
| `Math domain or range error` | Check function domains, angle mode and overflow. |
| `Invalid array index or rank` | Check DIM, the index bounds and the number of indices. |
| `Out of memory` | Check HEAP. Reduce the array or listing. Back up before NEW. |
| `RETURN without GOSUB` | Keep END before subroutines. Pair each call with RETURN. |


<a id="s16"></a>

## 16. Quick reference

### Which commands work where?

| Context | Usage |
|---|---|
| `Console` | HELP, LIST, RUN, BREAK, NEW, HEAP (ESP32), FRE, VARS, CLEAR, CONT, DELETE, RENUM, SAVE, LOAD. |
| `Both` | LET, PRINT, DIM, RAD, DEG, PREC, RANDOMIZE. Plain assignments also work. |
| `Program` | REM, INPUT, IF … THEN … ELSE, GOTO, GOSUB, RETURN, FOR … TO … STEP, NEXT, WHILE, WEND, END, STOP, ON, DO, LOOP, UNTIL, DEF FN, DATA, READ, RESTORE. |

### Copy a program to the computer

Stop a running program with BREAK. Enter LIST. Copy only the numbered lines into a plain text file with a .bas extension. To restore it, check the current listing, enter NEW if it can be cleared, and send the lines back in order. Wait for Ready. between lines. Verify with LIST before RUN.

<a id="extensions"></a>

### Editing and storage in v1.20

Use the console while idle. Back up the program before making changes.

| Command | Behavior |
|---|---|
| `LIST 20-60` | Include both endpoints. Also accepts `20`, `-60`, `20-` or no range for all lines. |
| `DELETE 20-60` | Remove a line or range. A range is required. |
| `RENUM 100,5` | Start at 100 and advance by 5. Defaults to 10,10. Updates literal GOTO, GOSUB, ON, RESTORE and numeric THEN/ELSE targets. Undefined targets, overflow or insufficient staging space cancel the edit. |
| `VARS` | Display scalars and array bounds. |
| `CLEAR` | Clear variables, arrays, functions, DATA position and execution state. Keep program lines. |
| `FRE` or `PRINT FRE()` | Free heap in bytes on ESP32. Host tests return zero. |
| `SAVE DEMO` | Write the listing to an ESP32 NVS slot. Reusing a name overwrites the slot. |
| `LOAD DEMO` | Validate and compile the saved listing before replacing the current one. Success clears variables. |

Names use 1–15 letters, digits or underscores, ignore case and may be quoted. The default is MAIN. Each slot holds up to 8192 bytes including an 8-byte header and 6 bytes per line plus source text. Available NVS space can reduce capacity. LOAD and RENUM temporarily need room for both listings. NEW leaves saved slots intact. SAVE stores source only. Keep a computer backup. The host emulates storage until process exit.

### Control flow and data in v1.20

- `STOP` pauses a program. Enter `CONT` to resume at the following statement with the same loop and call frames. BREAK, RUN, CLEAR, NEW, successful LOAD or editing the listing cancels the pause.
- `ON K GOTO 100,200` selects line 100 for 1 or 200 for 2. An integer outside the list falls through. Fractions are errors. `ON K GOSUB 100,200` returns to the next statement.
- `DO WHILE A<5` or `DO UNTIL A=5` checks before the body. Close with `LOOP`. For at least one iteration use `DO` and close with `LOOP UNTIL A=5`, `UNTIL A=5` or `LOOP WHILE A<5`. A bare DO and LOOP repeats indefinitely. Up to 32 DO frames can be active.
- `DATA 3,"A,B"` supplies constants in listing order. `READ N,T$` consumes them into scalars. Quote text fields. A type mismatch or exhaustion stops execution. Earlier assignments remain. `RESTORE` rewinds and `RESTORE 140` starts the search at existing line 140. RUN rewinds automatically.
- `DEF FNSQ(X)=X*X` defines a single-argument numeric function when executed. Use `PRINT FNSQ(3)`. The full name starts with FN and fits eight characters. Up to 16 definitions and three nested calls are supported. Recursion is rejected. The parameter uses a numeric scalar slot and its previous value is restored after the call.

Try [language120.bas](../test%20progs/programs/language120.bas). RUN prints the label and 14, then stops. CONT prints 3. Use LIST before and after RENUM to inspect the updated references.

### Common diagnostics

| Message | Usage |
|---|---|
| `Program memory full!` | Delete unused lines or combine related statements. |
| `Variable limit exceeded` | Reuse names. Check for misspellings. |
| `String too long` | Keep each result within 255 bytes. |
| `Input line too long` | Shorten the line or paste fewer commands at once. |
| `NEXT without matching FOR` | Check the innermost counter name and loop order. |
| `WEND without WHILE` | Check the opening WHILE and any jumps into the body. |
| `FOR stack overflow` | Reduce active depth. WHILE and GOSUB have similar diagnostics. |

<a id="s17"></a>

## Alphabetical index

**A**  [ABS](#s7) · [ACOS](#s10) · [ACOSD](#s11) · [ACOSH](#s10) · [ACOT](#s10) · [ACOTD](#s11) · [ACSC](#s10) · [ACSCD](#s11) · [AND](#s6) · [ASC](#s13) · [ASEC](#s10) · [ASECD](#s11) · [ASIN](#s10) · [ASIND](#s11) · [ASINH](#s10) · [ATAN](#s10) · [ATAN2](#s10) · [ATAN2D](#s11) · [ATAND](#s11) · [ATANH](#s10) · [ATN](#s10)

**B**  [BIN$](#s13) · [BREAK](#s2)

**C**  [CEIL](#s7) · [CHR$](#s13) · [COS](#s9) · [COSD](#s11) · [COSH](#s10) · [COT](#s9) · [COTD](#s11) · [CSC](#s9) · [CSCD](#s11)

**D**  [DEG](#s9) · [DIM](#s5)

**E**  [E](#s6) · [ELSE](#s4) · [END](#s4) · [EXP](#s8)

**F**  [FACT](#s8) · [FIX](#s7) · [FLOOR](#s7) · [FOR](#s5) · [FRAC](#s7)

**G**  [GOSUB](#s4) · [GOTO](#s4)

**H**  [HEAP](#s2) · [HELP](#s2) · [HEX$](#s13) · [HYPOT](#s8)

**I**  [IF](#s4) · [INPUT](#s3) · [INSTR](#s12) · [INT](#s7)

**L**  [LEFT$](#s12) · [LEN](#s12) · [LET](#s3) · [LIST](#s2) · [LN](#s8) · [LOG](#s8) · [LOG2](#s8) · [LOWER$](#s12)

**M**  [MAX](#s7) · [MID$](#s12) · [MILLIS](#s14) · [MIN](#s7)

**N**  [NEW](#s2) · [NEXT](#s5) · [NOT](#s6)

**O**  [OR](#s6)

**P**  [PI](#s6) · [POW](#s8) · [PREC](#s3) · [PRINT](#s3)

**R**  [RAD](#s9) · [RANDOMIZE](#s14) · [REM](#s2) · [RETURN](#s4) · [RIGHT$](#s12) · [RND](#s14) · [ROUND](#s7) · [RUN](#s2)

**S**  [SEC](#s9) · [SECD](#s11) · [SGN](#s7) · [SIN](#s9) · [SIND](#s11) · [SINH](#s10) · [SPACE$](#s13) · [SQR](#s8) · [SQRT](#s8) · [STEP](#s5) · [STR$](#s13) · [STRING$](#s13)

**T**  [TAN](#s9) · [TAND](#s11) · [TANH](#s10) · [THEN](#s4) · [TO](#s5)

**U**  [UPPER$](#s12)

**V**  [VAL](#s13)

**W**  [WEND](#s5) · [WHILE](#s5)

**X**  [XOR](#s6)
