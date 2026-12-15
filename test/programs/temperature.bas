10 REM Rolling average and threshold count
20 DIM A(4)
30 S=0:C=0
40 FOR I=1 TO 40
50 J=(I-1)%5
60 S=S-A(J):A(J)=18+(I*7)%13:S=S+A(J)
70 IF I>=5 AND S/5>24 THEN C=C+1
80 NEXT I
90 PRINT S/5:PRINT C
