; ---------------------------------------------------------------- VDP
wrvdp:  di
        ld a,b
        out (99h),a
        ld a,c
        or 80h
        out (99h),a
        ei
        ret
set_pal:
        di
        xor a
        out (99h),a
        ld a,80h + 16
        out (99h),a
        ld bc,209Ah
        otir
        ei
        ret
; コマンドが終わるのを待つ。1 回見るごとに割り込みを許す (大きな写しの間も時計とキーが止まらないように)
vdp_wait:
        di
        ld a,2
        out (99h),a
        ld a,80h + 15
        out (99h),a
        in a,(99h)
        push af
        xor a
        out (99h),a
        ld a,80h + 15
        out (99h),a
        pop af
        ei
        rrca
        ret nc
        call key_poll           ; 待っている間の短いキー押しも覚える
        jr vdp_wait
; cmd の 15 バイトを R32-R46 へ
vexec:  push hl
        push bc
        call vdp_wait
        di
        ld a,32
        out (99h),a
        ld a,80h + 17
        out (99h),a
        ld hl,cmd
        ld bc,0F9Bh
        otir
        ei
        pop bc
        pop hl
        ret

; FILL: 呼び出しの後ろの値で塗る (LMMV)
fill_i: pop hl
        ld de,cmd + 4
        ld bc,8
        ldir
        ld a,(hl)
        inc hl
        push hl
fill_go:
        ld (cmd + 12),a
        xor a
        ld (cmd + 13),a
        ld a,80h
        ld (cmd + 14),a
        jp vexec
; DE = x、B = y、HL = 幅、C = 高さ、A = 色 (ページ 0)。幅 0 なら何もしない
fillr:  push af
        ld a,h
        or l
        jr z,.no
        ld (cmd + 4),de
        ld (cmd + 8),hl
        ld l,b
        ld h,0
        ld (cmd + 6),hl
        ld l,c
        ld (cmd + 10),hl
        pop af
        jr fill_go
.no:    pop af
        ret
copy_i: pop hl
        ld de,cmd
        ld bc,12
        ldir
        ld a,(hl)
        inc hl
        push hl
copy_go:
        ld (cmd + 14),a
        xor a
        ld (cmd + 13),a
        jp vexec

; ---------------------------------------------------------------- 文字
; C = 文字の色 << 4 | 背景の色 -> 2 ドットずつの表
set_col:
        push hl
        ld hl,tcol
        ld a,c
        and 15
        ld b,a
        rlca
        rlca
        rlca
        rlca
        ld d,a                  ; 背景 << 4
        or b
        ld (hl),a               ; 00
        inc hl
        ld a,c
        and 0F0h
        ld e,a                  ; 文字 << 4
        rrca
        rrca
        rrca
        rrca
        ld c,a
        or d
        ld (hl),a               ; 01
        inc hl
        ld a,e
        or b
        ld (hl),a               ; 10
        inc hl
        ld a,e
        or c
        ld (hl),a               ; 11
        pop hl
        ret
; chbuf の BC バイトを HMMC で送る。cmd の行き先・大きさは入れてある。
hmmc:   ld a,(chbuf)
        ld (cmd + 12),a
        xor a
        ld (cmd + 13),a
        ld a,0F0h
        ld (cmd + 14),a
        call vexec
        di
        ld a,2
        out (99h),a
        ld a,80h + 15
        out (99h),a
        ld a,80h + 44           ; R17 = 44 (自動で進めない)
        out (99h),a
        ld a,80h + 17
        out (99h),a
        ld hl,chbuf + 1
        dec bc
.l:     in a,(99h)
        rlca
        jr nc,.l
        ld a,(hl)
        out (9Bh),a
        inc hl
        dec bc
        ld a,b
        or c
        jr nz,.l
        xor a
        out (99h),a
        ld a,80h + 15
        out (99h),a
        ei
        ret
; A = 文字、DE = x (偶数)、B = y、C = 色。DE が 8 進む
putc:   push hl
        push bc
        push de
        push af
        call key_poll
        ld (cmd + 4),de
        ld l,b
        ld h,0
        ld (cmd + 6),hl
        ld hl,8
        ld (cmd + 8),hl
        ld (cmd + 10),hl
        call set_col
        pop af
        cp 127
        jr nc,.q
        sub 32
        jr nc,.c
.q:     ld a,'?' - 32
.c:     ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,font
        add hl,de
        ld de,chbuf
        ld b,8
.r:     push bc
        ld c,(hl)
        inc hl
        ld b,4
        call exp2
        pop bc
        djnz .r
        ld bc,32
        call hmmc
        pop de
        ld hl,8
        add hl,de
        ex de,hl
        pop bc
        pop hl
        ret
; C の上から 2 ドットずつ B 組を色にして (DE) へ
exp2:   push hl
.l:     xor a
        rl c
        rla
        rl c
        rla
        push de
        ld e,a
        ld d,0
        ld hl,tcol
        add hl,de
        pop de
        ld a,(hl)
        ld (de),a
        inc de
        djnz .l
        pop hl
        ret
; HL = 文字列 (0 で終わる)、DE = x、B = y、C = 色
text:   ld a,(hl)
        or a
        ret z
        inc hl
        call putc
        jr text
text_i: pop hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld b,(hl)
        inc hl
        ld c,(hl)
        inc hl
        call text
        inc hl
        jp (hl)
; 漢字: HL = kfont の番号の列 (255 で終わる)、DE = x、B = y、C = 色、A = 横の倍率 (1, 2)
kstr:   ld (kw),a
.l:     ld a,(hl)
        cp 255
        ret z
        inc hl
        push hl
        push bc
        push de
        push af
        ld (cmd + 4),de
        ld l,b
        ld h,0
        ld (cmd + 6),hl
        ld hl,16
        ld (cmd + 10),hl
        ld a,(kw)
        dec a
        jr z,.w1
        add hl,hl
.w1:    ld (cmd + 8),hl
        call set_col
        pop af
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld de,kfont
        add hl,de
        ld de,chbuf
        ld b,32
.r:     push bc
        ld c,(hl)
        inc hl
        ld a,(kw)
        dec a
        jr nz,.x2
        ld b,4
        call exp2
        jr .n
.x2:    ld b,8                  ; 1 ドットを 2 ドットに
.x:     xor a
        rl c
        jr nc,.x0
        ld a,3
.x0:    push hl
        ld hl,tcol
        add a,l
        ld l,a
        jr nc,.x1
        inc h
.x1:    ld a,(hl)
        pop hl
        ld (de),a
        inc de
        djnz .x
.n:     pop bc
        djnz .r
        ld bc,128
        ld a,(kw)
        dec a
        jr z,.s
        ld bc,256
.s:     call hmmc
        pop de
        ld hl,(cmd + 8)
        add hl,de
        ex de,hl
        pop bc
        pop hl
        jr .l
