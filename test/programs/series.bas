10 REM Approximate pi with the first 5000 terms
20 S=0:D=1
30 FOR K=0 TO 4999
40 S=S+D/(2*K+1):D=-D
50 NEXT K
60 PRINT 4*S
