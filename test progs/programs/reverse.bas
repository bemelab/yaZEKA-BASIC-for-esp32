10 REM Reverse text containing BASIC delimiters
20 A$="Esp32:REM;THEN":B$=""
30 FOR I=LEN(A$) TO 1 STEP -1
40 B$=B$+MID$(A$,I,1)
50 NEXT I
60 PRINT UPPER$(B$)
70 PRINT INSTR(A$,"REM")
