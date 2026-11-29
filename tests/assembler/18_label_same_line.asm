; Label sharing a line, stacked labels, case-sensitive names

LOOP: ADD V0, 1
      SE V0, 5
      JP LOOP
FIRST: SECOND: THIRD: RET
      JP SECOND
      CALL THIRD
loop: JP loop
