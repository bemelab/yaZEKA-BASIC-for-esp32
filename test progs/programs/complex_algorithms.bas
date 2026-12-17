1 REM =============================================
2 REM   COMPLEX ALGORITHMS IN BASIC
3 REM   1. Gaussian Elimination (3x3 solver)
4 REM   2. Sieve of Eratosthenes
5 REM   3. Binary Search
6 REM   4. Matrix Multiplication
7 REM =============================================
10 PREC 6
11 RAD
15 PRINT "========================================"
16 PRINT "     COMPLEX ALGORITHM SHOWCASE"
17 PRINT "========================================"
18 PRINT
100 REM =========================================
101 REM   ALGORITHM 1: GAUSSIAN ELIMINATION
102 REM   Solves 3x3 system of linear equations
103 REM =========================================
104 REM   2x + 1y - 1z = 8
105 REM   -3x - 1y + 2z = -11
106 REM   -2x + 1y + 2z = -3
107 REM   Expected: x=2, y=3, z=-1
108 REM =========================================
110 PRINT "=== ALG 1: GAUSSIAN ELIMINATION ==="
111 PRINT "Solving 3x3 linear system:"
112 PRINT "  2x + y - z = 8"
113 PRINT "  -3x - y + 2z = -11"
114 PRINT "  -2x + y + 2z = -3"
115 PRINT
120 DIM G(12)
121 DIM U(3)
130 REM Row 0: coefficients and constant
131 G(0)=2
132 G(1)=1
133 G(2)=-1
134 G(3)=8
140 REM Row 1
141 G(4)=-3
142 G(5)=-1
143 G(6)=2
144 G(7)=-11
150 REM Row 2
151 G(8)=-2
152 G(9)=1
153 G(10)=2
154 G(11)=-3
160 PRINT "Initial matrix:"
161 FOR I=0 TO 2
162 PRINT "  ";
163 FOR J=0 TO 3
164 PRINT G(I*4+J); " ";
165 NEXT J
166 PRINT
167 NEXT I
168 PRINT
200 REM Forward elimination - Column 0
201 PRINT "Forward elimination..."
210 REM Eliminate G(1,0) using row 0
211 F=G(4)/G(0)
212 FOR J=0 TO 3
213 G(4+J)=G(4+J)-F*G(J)
214 NEXT J
220 REM Eliminate G(2,0) using row 0
221 F=G(8)/G(0)
222 FOR J=0 TO 3
223 G(8+J)=G(8+J)-F*G(J)
224 NEXT J
230 REM Eliminate G(2,1) using row 1
231 F=G(9)/G(5)
232 FOR J=0 TO 3
233 G(8+J)=G(8+J)-F*G(4+J)
234 NEXT J
240 PRINT "Upper triangular:"
241 FOR I=0 TO 2
242 PRINT "  ";
243 FOR J=0 TO 3
244 PRINT G(I*4+J); " ";
245 NEXT J
246 PRINT
247 NEXT I
248 PRINT
300 REM Back substitution
301 PRINT "Back substitution..."
310 U(2)=G(11)/G(10)
320 U(1)=(G(7)-G(6)*U(2))/G(5)
330 U(0)=(G(3)-G(1)*U(1)-G(2)*U(2))/G(0)
340 PRINT "Solution:"
341 PRINT "  x = "; U(0)
342 PRINT "  y = "; U(1)
343 PRINT "  z = "; U(2)
350 PRINT "Verification:"
351 PRINT "  2x+y-z = "; 2*U(0)+U(1)-U(2); " (expect 8)"
352 PRINT "  -3x-y+2z = "; -3*U(0)-U(1)+2*U(2); " (expect -11)"
353 PRINT "  -2x+y+2z = "; -2*U(0)+U(1)+2*U(2); " (expect -3)"
360 PRINT
500 REM =========================================
501 REM   ALGORITHM 2: SIEVE OF ERATOSTHENES
502 REM   Find all primes up to 50
503 REM =========================================
510 PRINT "=== ALG 2: SIEVE OF ERATOSTHENES ==="
511 PRINT "Finding primes up to 50"
512 PRINT
520 DIM P(51)
530 REM Initialize: 1=prime candidate, 0=composite
531 FOR I=0 TO 50
532 P(I)=1
533 NEXT I
534 P(0)=0
535 P(1)=0
540 REM Sieve process
541 FOR I=2 TO 7
542 IF P(I)=0 THEN 570
543 REM Mark multiples as composite
544 J=I*I
545 IF J>50 THEN 570
546 P(J)=0
547 J=J+I
548 IF J>50 THEN 570
549 GOTO 546
570 NEXT I
580 REM Display primes
581 PRINT "Primes: ";
582 C=0
583 FOR I=2 TO 50
584 IF P(I)=0 THEN 588
585 PRINT I; " ";
586 C=C+1
588 NEXT I
589 PRINT
590 PRINT "Count: "; C; " primes"
591 PRINT
700 REM =========================================
701 REM   ALGORITHM 3: BINARY SEARCH
702 REM   Search in sorted array
703 REM =========================================
710 PRINT "=== ALG 3: BINARY SEARCH ==="
711 PRINT "Searching in sorted array"
712 PRINT
720 DIM B(16)
721 REM Create sorted array: 5,10,15,...,80
722 FOR I=0 TO 15
723 B(I)=(I+1)*5
724 NEXT I
725 PRINT "Array: ";
726 FOR I=0 TO 15
727 PRINT B(I); " ";
728 NEXT I
729 PRINT
730 PRINT
740 REM Search for value 35
741 T=35
742 PRINT "Searching for "; T
743 L=0
744 H=15
745 O=-1
746 STEPS=0
750 IF L>H THEN 790
751 STEPS=STEPS+1
752 Z=(L+H)/2
753 Z=FLOOR(Z)
754 PRINT "  Step "; STEPS; ": L="; L; " H="; H; " mid="; Z; " val="; B(Z)
755 IF B(Z)=T THEN 780
756 IF B(Z)<T THEN 770
757 H=Z-1
758 GOTO 750
770 L=Z+1
771 GOTO 750
780 O=Z
790 IF O=-1 THEN 795
791 PRINT "Found at index "; O
792 GOTO 796
795 PRINT "Not found"
796 PRINT
800 REM Search for value 42 (not in array)
801 T=42
802 PRINT "Searching for "; T
803 L=0
804 H=15
805 O=-1
806 STEPS=0
810 IF L>H THEN 850
811 STEPS=STEPS+1
812 Z=(L+H)/2
813 Z=FLOOR(Z)
814 PRINT "  Step "; STEPS; ": L="; L; " H="; H; " mid="; Z; " val="; B(Z)
815 IF B(Z)=T THEN 840
816 IF B(Z)<T THEN 830
817 H=Z-1
818 GOTO 810
830 L=Z+1
831 GOTO 810
840 O=Z
850 IF O=-1 THEN 855
851 PRINT "Found at index "; O
852 GOTO 860
855 PRINT "Not found"
860 PRINT
900 REM =========================================
901 REM   ALGORITHM 4: MATRIX MULTIPLICATION
902 REM   Multiply two 3x3 matrices
903 REM =========================================
910 PRINT "=== ALG 4: MATRIX MULTIPLY ==="
911 PRINT "Result = Mat1 * Mat2 (3x3)"
912 PRINT
920 DIM M(9)
921 DIM N(9)
922 DIM R(9)
930 REM Matrix M (first matrix)
931 M(0)=1
932 M(1)=2
933 M(2)=3
934 M(3)=4
935 M(4)=5
936 M(5)=6
937 M(6)=7
938 M(7)=8
939 M(8)=9
940 REM Matrix N (second matrix)
941 N(0)=9
942 N(1)=8
943 N(2)=7
944 N(3)=6
945 N(4)=5
946 N(5)=4
947 N(6)=3
948 N(7)=2
949 N(8)=1
950 PRINT "Matrix 1:"
951 FOR I=0 TO 2
952 PRINT "  ";
953 FOR J=0 TO 2
954 PRINT M(I*3+J); " ";
955 NEXT J
956 PRINT
957 NEXT I
958 PRINT
960 PRINT "Matrix 2:"
961 FOR I=0 TO 2
962 PRINT "  ";
963 FOR J=0 TO 2
964 PRINT N(I*3+J); " ";
965 NEXT J
966 PRINT
967 NEXT I
968 PRINT
970 REM Multiply: R = M * N
971 FOR I=0 TO 2
972 FOR J=0 TO 2
973 S=0
974 FOR K=0 TO 2
975 S=S+M(I*3+K)*N(K*3+J)
976 NEXT K
977 R(I*3+J)=S
978 NEXT J
979 NEXT I
980 PRINT "Result:"
981 FOR I=0 TO 2
982 PRINT "  ";
983 FOR J=0 TO 2
984 PRINT R(I*3+J); " ";
985 NEXT J
986 PRINT
987 NEXT I
988 PRINT
1000 REM =========================================
1001 REM   ALGORITHM 5: NEWTON-RAPHSON
1002 REM   Find cube root of 27
1003 REM =========================================
1010 PRINT "=== ALG 5: NEWTON-RAPHSON ==="
1011 PRINT "Finding cube root of 27"
1012 PRINT "f(x) = x^3 - 27"
1013 PRINT
1020 V=27
1021 X=5
1022 PRINT "Initial guess: "; X
1030 I=1
1031 Y=X^3-V
1032 D=3*X^2
1033 IF D=0 THEN 1050
1034 X=X-Y/D
1035 PRINT "  Iter "; I; ": x="; X; " err="; ABS(X^3-V)
1036 IF ABS(X^3-V)<0.000001 THEN 1050
1037 I=I+1:IF I<=10 THEN 1031
1050 PRINT "Cube root of 27 = "; X
1051 PRINT "Verify: "; X; "^3 = "; X^3
1052 PRINT
1100 REM =========================================
1101 REM   ALGORITHM 6: TAYLOR SERIES FOR SIN(X)
1102 REM   sin(x) = x - x^3/3! + x^5/5! - ...
1103 REM =========================================
1110 PRINT "=== ALG 6: TAYLOR SERIES SIN ==="
1111 PRINT "Computing sin(PI/6) via Taylor"
1112 PRINT
1120 X=PI/6
1121 S=0
1122 T=X
1123 PRINT "x = PI/6 = "; X
1124 PRINT
1130 FOR I=0 TO 8
1131 S=S+T
1132 PRINT "  n="; I; " term="; T; " sum="; S
1133 T=-T*X*X/((2*I+2)*(2*I+3))
1134 NEXT I
1140 PRINT
1141 PRINT "Taylor sum = "; S
1142 PRINT "SIN(PI/6) = "; SIN(X)
1143 PRINT "Error = "; ABS(S-SIN(X))
1144 PRINT
1200 REM =========================================
1201 REM   ALGORITHM 7: FIBONACCI SEQUENCE
1202 REM =========================================
1210 PRINT "=== ALG 7: FIBONACCI ==="
1211 PRINT "First 20 Fibonacci numbers"
1212 PRINT
1220 DIM W(20)
1221 W(0)=0
1222 W(1)=1
1223 FOR I=2 TO 19
1224 W(I)=W(I-1)+W(I-2)
1225 NEXT I
1230 FOR I=0 TO 19
1231 PRINT "F"; I; "="; W(I); " ";
1232 IF I%5=4 THEN 1234
1233 GOTO 1235
1234 PRINT
1235 NEXT I
1236 PRINT
1240 PRINT "F19/F18 = "; W(19)/W(18)
1241 PRINT "Golden = "; (1+SQRT(5))/2
1242 PRINT
1300 REM =========================================
1301 REM   ALGORITHM 8: NUMERICAL INTEGRATION
1302 REM   Trapezoidal rule for integral of x^2
1303 REM   from 0 to 1 (exact = 1/3)
1304 REM =========================================
1310 PRINT "=== ALG 8: TRAPEZOIDAL RULE ==="
1311 PRINT "Integral of x^2 from 0 to 1"
1312 PRINT
1320 REM Use 10 intervals
1321 Q=10
1322 H=1/Q
1323 S=0
1330 REM First and last terms (half weight)
1331 S=S+0
1332 S=S+1/2
1340 REM Middle terms
1341 FOR I=1 TO Q-1
1342 X=I*H
1343 S=S+X*X
1344 NEXT I
1350 S=S*H
1351 PRINT "n=10: "; S
1360 REM Use 100 intervals
1361 Q=100
1362 H=1/Q
1363 S=0
1364 S=S+0
1365 S=S+1/2
1366 FOR I=1 TO Q-1
1367 X=I*H
1368 S=S+X*X
1369 NEXT I
1370 S=S*H
1371 PRINT "n=100: "; S
1372 PRINT "Exact: "; 1/3
1373 PRINT
1400 REM =========================================
1401 REM   ALGORITHM 9: SELECTION SORT
1402 REM =========================================
1410 PRINT "=== ALG 9: SELECTION SORT ==="
1411 PRINT
1420 DIM A(10)
1421 A(0)=64
1422 A(1)=25
1423 A(2)=12
1424 A(3)=22
1425 A(4)=11
1426 A(5)=89
1427 A(6)=37
1428 A(7)=54
1429 A(8)=18
1430 A(9)=3
1440 PRINT "Before: ";
1441 FOR I=0 TO 9
1442 PRINT A(I); " ";
1443 NEXT I
1444 PRINT
1450 REM Selection sort
1451 FOR I=0 TO 8
1452 K=I
1453 FOR J=I+1 TO 9
1454 IF A(J)>=A(K) THEN 1456
1455 K=J
1456 NEXT J
1457 IF K=I THEN 1462
1458 T=A(I)
1459 A(I)=A(K)
1460 A(K)=T
1462 NEXT I
1470 PRINT "After:  ";
1471 FOR I=0 TO 9
1472 PRINT A(I); " ";
1473 NEXT I
1474 PRINT
1475 PRINT
1500 REM =========================================
1501 REM   ALGORITHM 10: QUADRATIC FORMULA
1502 REM   Solve ax^2 + bx + c = 0
1503 REM =========================================
1510 PRINT "=== ALG 10: QUADRATIC SOLVER ==="
1512 PRINT
1520 REM Example: x^2 - 5x + 6 = 0 (roots: 2, 3)
1521 P=1
1522 Q=-5
1523 R=6
1524 PRINT "Equation: x^2 - 5x + 6 = 0"
1530 D=Q*Q-4*P*R
1531 PRINT "Discriminant = "; D
1540 IF D<0 THEN 1570
1541 X=(-Q+SQRT(D))/(2*P)
1542 Y=(-Q-SQRT(D))/(2*P)
1543 PRINT "Root 1 = "; X
1544 PRINT "Root 2 = "; Y
1545 PRINT "Check R1: "; P*X*X+Q*X+R
1546 PRINT "Check R2: "; P*Y*Y+Q*Y+R
1547 GOTO 1580
1570 PRINT "Complex roots"
1580 PRINT
1590 REM Example 2: 2x^2 + 4x - 6 = 0 (roots: 1, -3)
1591 P=2
1592 Q=4
1593 R=-6
1594 PRINT "Equation: 2x^2 + 4x - 6 = 0"
1595 D=Q*Q-4*P*R
1596 PRINT "Discriminant = "; D
1597 X=(-Q+SQRT(D))/(2*P)
1598 Y=(-Q-SQRT(D))/(2*P)
1599 PRINT "Root 1 = "; X
1600 PRINT "Root 2 = "; Y
1601 PRINT "Check R1: "; P*X*X+Q*X+R
1602 PRINT "Check R2: "; P*Y*Y+Q*Y+R
1603 PRINT
9000 REM =========================================
9001 REM   END OF ALGORITHM SHOWCASE
9002 REM =========================================
9010 PRINT "========================================"
9020 PRINT "   10 ALGORITHMS COMPLETED"
9030 PRINT "========================================"
9999 END
