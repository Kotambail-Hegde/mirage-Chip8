; EXPECTED FAILURE: Overlaps previously assembled data at 0x301
; CLS occupies 0x300-0x301, the DB lands on 0x301

    ORG 0x300
    CLS
    ORG 0x301
    DB 0x01
