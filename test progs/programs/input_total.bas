10 REM Enter a product label, quantity and unit price
20 INPUT "Label? ";A$
30 INPUT "Count? ";N:INPUT "Price? ";P
40 PRINT UPPER$(A$)
50 IF N>0 THEN GOSUB 100:PRINT T ELSE PRINT "INVALID"
60 END
100 T=N*P
110 RETURN
