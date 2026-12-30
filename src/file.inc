; ---------------------------------------------------------------- ファイル (BDOS、FCB)
; HL = 11 文字の名前 -> FCB。ドライブは今のドライブ (0)
mkfcb:  ld de,fcb
        xor a
        ld (de),a
        inc de
        ld bc,11
        ldir
        ld b,25
.z:     ld (de),a
        inc de
        djnz .z
        ret
fsetup: ld hl,1                 ; レコード長 1、先頭から
        ld (fcb + 14),hl
        dec hl
        ld (fcb + 33),hl
        ld (fcb + 35),hl
        ret
; DE = 場所、HL = 長さ、A = BDOS の番号 (26h 書く / 27h 読む) -> A、HL = 読んだ長さ
fio:    push hl
        push af
        ld c,1Ah
        call BDOS
        pop af
        pop hl
        ld c,a
        ld de,fcb
        jp BDOS
fcb1:   ld c,a                  ; A = 番号
        ld de,fcb
        jp BDOS

; CPING.DAT (65536 バイト) を VRAM のページ 1 へ (表示はページ 0) -> Cy=1: だめ
load_dat:
        call aq_flush
        ld hl,n_dat
        call mkfcb
        ld a,0Fh
        call fcb1
        or a
        scf
        ret nz
        call fsetup
        ld b,16
        ld c,0
.l:     push bc
        ld de,BUF
        ld hl,BUFSZ
        ld a,27h
        call fio
        ld de,BUFSZ
        or a
        sbc hl,de
        pop bc
        jr nz,.ng
        push bc
        ld a,c                  ; VRAM 10000h + c * 4096
        rrca
        rrca
        and 3
        or 4
        di
        out (99h),a             ; R14 = A16-A14
        ld a,80h + 14
        out (99h),a
        xor a
        out (99h),a
        ld a,c
        and 3
        rlca
        rlca
        rlca
        rlca
        or 40h
        out (99h),a
        ld hl,BUF
        ld a,16
        ld bc,98h
.o:     otir
        dec a
        jr nz,.o
        ei
        pop bc
        inc c
        djnz .l
        call .r14
        ld a,10h
        call fcb1
        or a
        ret
.ng:    ld a,10h
        call fcb1
        call .r14
        scf
        ret
.r14:   ld bc,14
        jp wrvdp

; 記録 (CPING.LOG): "CWL1" + 件数 + 記録 8 つ
LOGLEN  equ 5 + RECSZ * NREC
log_load:
        ld hl,n_log
        call mkfcb
        ld a,0Fh
        call fcb1
        or a
        ret nz
        call fsetup
        ld de,BUF
        ld hl,LOGLEN
        ld a,27h
        call fio
        push hl
        ld a,10h
        call fcb1
        pop hl
        ld de,LOGLEN
        or a
        sbc hl,de
        ret nz
        ld hl,BUF
        ld de,s_magic
        ld b,4
.m:     ld a,(de)
        cp (hl)
        ret nz
        inc hl
        inc de
        djnz .m
        ld a,(hl)
        cp NREC + 1
        ret nc
        ld (nrec),a
        inc hl
        ld de,recs
        ld bc,RECSZ * NREC
        ldir
        ret
; PC が書いている間 (HOLD) は後にする
log_save:
        ld a,(aq_hold)
        or a
        ret nz
        ld (log_dirty),a
        ld hl,s_magic
        ld de,BUF
        ld bc,4
        ldir
        ld a,(nrec)
        ld (de),a
        inc de
        ld hl,recs
        ld bc,RECSZ * NREC
        ldir
        call aq_flush
        ld hl,n_log
        call mkfcb
        ld a,16h
        call fcb1
        or a
        ret nz
        call fsetup
        ld de,BUF
        ld hl,LOGLEN
        ld a,26h
        call fio
        ld a,10h
        call fcb1
        jp aq_flush
; 今の結果を先頭に足す
log_add:
        ld hl,recs + RECSZ * (NREC - 1) - 1
        ld de,recs + RECSZ * NREC - 1
        ld bc,RECSZ * (NREC - 1)
        lddr
        ld c,2Ah                ; 日付: D = 月、E = 日
        call BDOS
        ld a,d
        ld (recs + R_MON),a
        ld a,e
        ld (recs + R_DAY),a
        ld c,2Ch                ; 時刻: H = 時、L = 分
        call BDOS
        ld a,h
        ld (recs + R_HOUR),a
        ld a,l
        ld (recs + R_MIN),a
        ld hl,(r_down)
        ld (recs + R_DOWN),hl
        ld hl,(r_up)
        ld (recs + R_UP),hl
        ld hl,(p_ms)
        ld (recs + R_PING),hl
        ld a,(p_loss)
        ld (recs + R_LOSS),a
        ld a,1
        ld (recs + R_FLAG),a
        ld (log_dirty),a
        ld a,(nrec)
        cp NREC
        ret nc
        inc a
        ld (nrec),a
        ret
n_dat:  db "CPING   DAT"
n_log:  db "CPING   LOG"
s_magic: db "CWL1"
