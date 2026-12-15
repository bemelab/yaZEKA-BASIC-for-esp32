10 REM Bubble sort with duplicates and negative values
20 DIM A(7)
30 A(0)=9:A(1)=-2:A(2)=7:A(3)=0
40 A(4)=7:A(5)=1:A(6)=-8:A(7)=3
50 FOR I=7 TO 1 STEP -1
60 FOR J=0 TO I-1
70 IF A(J)>A(J+1) THEN T=A(J):A(J)=A(J+1):A(J+1)=T
80 NEXT J
90 NEXT I
100 FOR I=0 TO 7:PRINT A(I):NEXT I
