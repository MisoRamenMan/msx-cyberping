; ---------------------------------------------------------------- 街の画面
show_main:
        xor a
        ld (page),a
        call build_town
        COPY 0, 256, 0, 0, 512, 212, HMMM
        call drops_off
        call draw_speed
        call draw_leds
        call flame_draw
        call draw_info
        jp draw_sign

; ビル (高さ = 速さの記録。左 7 つ = 下り、右 6 つ = 上り、新しいほど右)
build_town:
        COPY 0, 212, 100, 351, 262, 44, HMMM
        ld b,13
        ld de,0                 ; 部品の x
        ld hl,bw_tab
.l:     push bc
        push hl
        push de
        ld a,(hl)
        ld l,a
        ld h,0
        ld (cmd + 8),hl         ; 幅
        ld (cmd + 0),de
        ld hl,100
        add hl,de
        ld (cmd + 4),hl
        ld hl,468
        ld (cmd + 2),hl
        ld a,13
        sub b                   ; 何番目
        call bld_h              ; A = 高さ
        ld l,a
        ld h,0
        ld (cmd + 10),hl
        ex de,hl
        ld hl,256 + 139
        or a
        sbc hl,de
        ld (cmd + 6),hl
        ld a,HMMM
        call copy_go
        pop de
        pop hl
        ld a,(hl)
        inc hl
        add a,e
        ld e,a
        jr nc,.n
        inc d
.n:     pop bc
        djnz .l
        COPY 264, 468, 100, 382, 248, 13, LMMMT
        COPY 264, 481, 348, 382, 14, 13, LMMMT
        ld a,(page)
        or a
        ret nz
        COPY 100, 351, 100, 95, 262, 44, HMMM
        ret
; A = ビルの番号 0-12 -> A = 高さ 8-44
bld_h:  cp 7
        jr nc,.up
        ld b,a
        ld a,6
        sub b                   ; 何回前か
        ld de,R_DOWN
        jr .g
.up:    ld b,a
        ld a,12
        sub b
        ld de,R_UP
.g:     ld b,a
        ld a,(nrec)
        dec a
        cp 0FFh
        jr z,.none
        cp b
        jr c,.none
        ld a,b
        call rec_ptr            ; HL = 記録
        add hl,de
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld a,d
        and e
        inc a
        jr z,.none
        ld hl,430
        or a
        sbc hl,de
        jr c,.max
        ex de,hl                ; 10 + v * 34 / 400 ≒ v * 22 / 256
        ld de,22
        call mul16
        ld a,h
        add a,10
        cp 45
        ret c
.max:   ld a,44
        ret
.none:  ld a,8
        ret
; A = 何回前か -> HL = 記録 (recs は新しい順)
rec_ptr:
        push de
        ld l,a
        ld h,0
        add hl,hl
        add hl,hl
        ld e,l
        ld d,h
        add hl,hl
        add hl,de               ; x12
        ld de,recs
        add hl,de
        pop de
        ret

; 7 セグメントの数字
draw_speed:
        call draw_down
draw_up:
        ld hl,(r_up)
        ld ix,seg_small
        jr seg_pg
draw_down:
        ld hl,(r_down)
        ld ix,seg_big
seg_pg: ld a,(page)
        or a
        ret nz
        jp seg3
seg_big:    dw 400
            db 16, 22, 26, 3, 7, 15, 1, 104
seg_small:  dw 428
            db 63, 16, 18, 2, 13, 2, 1, 78
; HL = 0.1 単位 (0FFFFh = "--.-")。1000 以上は小数なしの 3 けた
seg3:   push hl
        ld de,1000              ; 並び (小数点の有無) が変わるときだけ全部消す
        ld a,h
        and l
        inc a
        scf
        jr z,.ly
        or a
        sbc hl,de
.ly:    ld a,0
        rla
        cp (ix + 8)
        jr z,.same
        ld (ix + 8),a
        ld e,(ix + 0)
        ld d,(ix + 1)
        ld b,(ix + 2)
        ld c,(ix + 4)
        ld l,(ix + 9)
        ld h,0
        ld a,(ix + 7)
        call fillr
.same:  pop hl
        ld a,(ix + 0)
        ld (clipx),a
        ld a,(ix + 1)
        ld (clipx + 1),a
        ld a,h
        and l
        inc a
        jr nz,.v
        ld b,40h                ; 真ん中の棒だけ
        call seg
        ld b,40h
        call seg
        call segdot
        ld b,40h
        jp seg
.v:     ld de,1000
        or a
        sbc hl,de
        add hl,de
        ld c,1                  ; 小数点あり
        jr c,.dv
        ld (d32),hl
        ld hl,0
        ld (d32 + 2),hl
        ld de,10
        call div32
        ld hl,(d32)
        ld de,1000
        or a
        sbc hl,de
        add hl,de
        jr c,.i
        ld hl,999
.i:     ld c,0
.dv:    push bc
        call u16str
        ld hl,(nptr)
        ld de,nbuf
        or a
        sbc hl,de
        ld a,l                  ; けた数
        ld hl,nbuf
        pop bc
        ld b,3                  ; 残りのけた
        ld e,a
.d:     ld a,b
        dec a
        cp e
        jr c,.dig
        ld a,b                  ; 前の空き (小数点の前の 0 は出す)
        cp 2
        ld a,0
        jr nz,.put
        bit 0,c
        jr z,.put
        ld a,3Fh
        jr .put
.dig:   ld a,(hl)
        inc hl
        push hl
        sub '0'
        ld hl,segtab
        add a,l
        ld l,a
        jr nc,.h
        inc h
.h:     ld a,(hl)
        pop hl
.put:   push hl
        push de
        push bc
        ld b,a
        call seg
        pop bc
        push bc
        ld a,b
        cp 2
        jr nz,.nd
        bit 0,c
        call nz,segdot
.nd:    pop bc
        pop de
        pop hl
        djnz .d
        ret
; bit0-6 = a b c d e f g
segtab: db 3Fh, 06h, 5Bh, 4Fh, 66h, 6Dh, 7Dh, 07h, 7Fh, 6Fh
; B = 点ける棒。(clipx) の所に出して次のけたへ
seg:    ld c,b
        call seg.on
        call seg.a
        call seg.on
        call seg.b
        call seg.on
        call seg.cc
        call seg.on
        call seg.dd
        call seg.on
        call seg.e
        call seg.on
        call seg.f
        call seg.on
        call seg.g
        ld a,(ix + 3)
        add a,8
        jr segadv
seg.on: ld a,(ix + 6)            ; C の下のビット = 点く。(segc) に色
        srl c
        jr c,.c
        ld a,(ix + 7)
.c:     ld (segc),a
        ret
segc:   db 0
segadv: ld hl,(clipx)
        add a,l
        ld l,a
        jr nc,.n
        inc h
.n:     ld (clipx),hl
        ret
seg.a:  ld b,(ix + 2)
        jr seg.hz
seg.g:  ld a,(ix + 4)           ; y + 高さ / 2 - 太さ / 2
        srl a
        add a,(ix + 2)
        ld b,a
        ld a,(ix + 5)
        srl a
        neg
        add a,b
        ld b,a
        jr seg.hz
seg.dd: ld a,(ix + 2)
        add a,(ix + 4)
        sub (ix + 5)
        ld b,a
seg.hz: push bc                 ; 横棒: x + 太さ、幅 - 太さ * 2
        ld a,(ix + 5)
        ld hl,(clipx)
        add a,l
        ld e,a
        ld d,h
        jr nc,.n1
        inc d
.n1:    ld a,(ix + 3)
        sub (ix + 5)
        sub (ix + 5)
        ld l,a
        ld h,0
        ld c,(ix + 5)
        ld a,(segc)
        call fillr
        pop bc
        ret
seg.f:  xor a
        jr seg.vu
seg.b:  call seg.rx
seg.vu: push bc
        push af
        ld b,(ix + 2)
        inc b
        jr seg.v
seg.e:  xor a
        jr seg.vd
seg.cc: call seg.rx
seg.vd: push bc
        push af
        ld a,(ix + 4)
        srl a
        add a,(ix + 2)
        inc a
        ld b,a
seg.v:  pop af                  ; 縦棒: x + A、幅 = 太さ * 2、高さ = 高さ / 2 - 2
        ld hl,(clipx)
        add a,l
        ld e,a
        ld d,h
        jr nc,.n2
        inc d
.n2:    ld a,(ix + 5)
        add a,a
        ld l,a
        ld h,0
        ld a,(ix + 4)
        srl a
        sub 2
        ld c,a
        ld a,(segc)
        call fillr
        pop bc
        ret
seg.rx: ld a,(ix + 3)
        sub (ix + 5)
        sub (ix + 5)
        ret
segdot: ld a,(ix + 2)
        add a,(ix + 4)
        sub (ix + 5)
        ld b,a
        ld c,(ix + 5)
        ld a,c
        add a,a
        ld l,a
        ld h,0
        ld de,(clipx)
        ld a,(ix + 6)
        call fillr
        ld a,(ix + 5)
        add a,a
        add a,6
        jp segadv

; 接続品質のランプ (下から)
draw_leds:
        ld b,5
        ld c,91
.l:     push bc
        ld a,5
        sub b
        ld hl,p_bars
        cp (hl)
        ld a,14
        jr c,.on
        ld a,2
.on:    ld b,c
        ld c,8
        ld de,61
        ld hl,22
        call fillr
        pop bc
        ld a,c
        sub 11
        ld c,a
        djnz .l
        ret

; 下の欄
draw_info:
        call lstart
        ld hl,rname
        ld a,(rhave)
        or a
        jr nz,.r
        ld hl,s_dash
.r:     call lstr
        ld a,13
        call lpad
        ld de,48
        ld bc,186 << 8 | 70h
        call .t
        ld hl,ip_my
        ld de,212
        ld b,167
        call .ip
        ld hl,ip_gw
        ld de,212
        ld b,186
        call .ip
        call lstart
        ld hl,ip_wan
        ld a,(hl)
        or a
        jr nz,.w
        ld hl,s_dash
        jr .wo
.w:     ld a,(hide_ip)
        or a
        jr z,.wo
        ld hl,s_mask
.wo:    call lstr
        ld a,15
        call lpad
        ld de,376
        ld bc,167 << 8 | 60h
        call .t
        call lstart
        ld hl,srvname
        ld a,(hl)
        or a
        jr nz,.sv
        ld hl,s_dash
.sv:    call lstr
        ld a,6
        call lpad
        ld de,376
        ld bc,186 << 8 | 60h
        call .t
        ; 応答と損失
        call lstart
        ld a,(p_have)
        or a
        jr z,.np
        ld a,(p_ok)
        or a
        jr z,.pl
        ld hl,(p_ms)
        call lnum
        ld hl,s_ms
        call lstr
        ld a,' '
        call lchr
.pl:    ld a,(p_loss)
        ld l,a
        ld h,0
        call lnum
        ld a,'%'
        call lchr
.np:    ld de,428
        ld bc,186 << 8 | 0E0h
        ld a,(p_loss)
        cp 5
        jr c,.pc
        ld c,80h
.pc:    ld a,10
        jp lright
.ip:    push de
        push bc
        call lstart
        ld a,(hl)
        inc hl
        or (hl)
        dec hl
        jr nz,.i1
        ld hl,s_dash
        call lstr
        jr .i2
.i1:    call lip
.i2:    ld a,15
        call lpad
        pop bc
        pop de
        ld c,60h
.t:     ld hl,lbuf
        jp text

; 右下の看板: (sign) 0 = 待機中、1 = 通信中、2 = 異常。下に段階の文字
draw_sign:
        ld a,(page)
        or a
        ret nz
        ld a,(sign)
        ld hl,k_idle
        ld c,50h
        or a
        jr z,.p
        ld hl,k_busy
        ld c,60h
        dec a
        jr z,.p
        ld hl,k_err
        ld c,80h
.p:     ld de,448
        ld b,102
        ld a,1
        call kstr
draw_stage:
        ld a,(page)
        or a
        ret nz
        call lstart
        ld hl,(stage)
        call lstr
        ld a,8
        call lpad
        ld hl,lbuf
        ld de,440
        ld bc,124 << 8 | 50h
        jp text
; A = 看板、HL = 段階の文字
set_sign:
        push af
        dec a
        jr z,.k                 ; 測定が終わったら、測定中に押されたキーは忘れる
        xor a
        ld (klatch),a
.k:     pop af
        ld (sign),a
        ld (stage),hl
        jr draw_sign
sign:   db 0
stage:  dw s_empty
s_empty: db 0
s_dash: db "---", 0
s_mask: db "***.***.***.***", 0
s_ms:   db "ms", 0

; ---------------------------------------------------------------- 雨・炎・車
anim_init:
        call now
        ld a,h
        or l
        jr nz,.s
        inc l
.s:     ld (seed),hl
        ld hl,16
        ld (carx),hl
        ld hl,300
        ld (carx + 2),hl
        ret
rnd:    push hl                 ; A = 乱数 (16 ビットのシフト)
        ld hl,(seed)
        add hl,hl
        jr nc,.n
        ld a,l
        xor 2Dh
        ld l,a
.n:     ld (seed),hl
        ld a,h
        xor l
        pop hl
        ret
; 画面を描き直したので、出ている雨はないことにする
drops_off:
        ld hl,drops + 3
        ld de,4
        ld b,NDROP
.l:     ld (hl),0
        add hl,de
        djnz .l
        ret
anim:   ld hl,acnt
        inc (hl)
        ld a,(hl)
        and 1
        ret nz
        ld a,(page)
        or a
        ld b,4                  ; 小さな画面が出ているときは左下だけ
        jr nz,.n
        ld b,NDROP
.n:     push bc
        ld ix,drops
.e:     push bc                 ; 消す
        bit 0,(ix + 3)
        call nz,drop_erase
        ld bc,4
        add ix,bc
        pop bc
        djnz .e
        ld a,(page)
        or a
        call z,cars
        ld a,(page)
        or a
        call z,flames
        pop bc
        ld ix,drops
        ld c,0
.d:     push bc
        call drop_step
        ld bc,4
        add ix,bc
        pop bc
        inc c
        djnz .d
        ; ネオンのちらつき
        ld a,(page)
        or a
        ret nz
        ld a,(acnt)
        cp 40
        ld a,15
        jr z,.nb
        ld a,(acnt)
        cp 46
        ld a,8
        jr z,.nb
        ret
.nb:    push af
        ld de,6
        ld b,34
        ld hl,42
        ld c,1
        call fillr
        pop af
        push af
        ld de,6
        ld b,106
        ld hl,42
        ld c,1
        call fillr
        pop af
        push af
        ld de,6
        ld b,34
        ld hl,2
        ld c,73
        call fillr
        pop af
        ld de,46
        ld b,34
        ld hl,2
        ld c,73
        jp fillr

drop_erase:
        ld l,(ix + 0)
        ld h,(ix + 1)
        ld (cmd + 0),hl
        ld (cmd + 4),hl
        ld l,(ix + 2)
        ld h,0
        ld (cmd + 6),hl
        inc h
        ld (cmd + 2),hl
        ld hl,4
        ld (cmd + 8),hl
        ld l,7
        ld (cmd + 10),hl
        ld a,HMMM
        jp copy_go
; C = 雨の番号。動かして描く
drop_step:
        call key_poll
        ld a,c
        ld hl,zone_l            ; 0-3 左下、4-7 右下、ほかは街
        cp 4
        jr c,.z
        ld hl,zone_r
        cp 8
        jr c,.z
        ld hl,zone_c
.z:     push hl
        pop iy
        bit 0,(ix + 3)
        jr z,.new
        ld a,(ix + 2)
        add a,8
        ld (ix + 2),a
        cp (iy + 4)
        jr nc,.new
        ld l,(ix + 0)
        ld h,(ix + 1)
        dec hl
        dec hl
        dec hl
        dec hl
        ld (ix + 0),l
        ld (ix + 1),h
        ld e,(iy + 0)
        ld d,(iy + 1)
        or a
        sbc hl,de
        jr c,.new
        jr .draw
.new:   call rnd                ; x = 左端 + 乱数 (幅のマスク)
        and (iy + 2)
        and 0FEh
        ld l,a
        ld h,0
        ld e,(iy + 0)
        ld d,(iy + 1)
        add hl,de
        ld (ix + 0),l
        ld (ix + 1),h
        call rnd
        and 31
        add a,(iy + 3)
        ld (ix + 2),a
        ld (ix + 3),1
.draw:  ld l,(ix + 0)
        ld h,(ix + 1)
        inc hl
        inc hl
        inc hl
        ld (cmd + 4),hl
        ld l,(ix + 2)
        ld h,0
        ld (cmd + 6),hl
        ld hl,6
        ld (cmd + 8),hl
        ld l,3
        ld (cmd + 10),hl
        ld a,10
        ld (cmd + 12),a
        ld a,5                  ; 縦が長い、左へ
        ld (cmd + 13),a
        ld a,70h                ; LINE
        ld (cmd + 14),a
        jp vexec
; x の左端 (2)、乱数のマスク、出始めの y、下の端
zone_l: dw 4
        db 63, 110, 143
zone_r: dw 356
        db 63, 98, 143
zone_c: dw 102
        db 239, 0, 122

; 車: 背景と重ねてから 1 回で写す (ちらつかない)。x は 16-350 (100-350 だけ見える)
cars:   ld hl,(carx)
        inc hl
        inc hl
        ld de,352
        or a
        sbc hl,de
        add hl,de
        jr c,.a
        ld hl,16
.a:     ld (carx),hl
        ld de,28
        ld bc,264
        call car
        ld hl,(carx + 2)
        dec hl
        dec hl
        ld de,14
        or a
        sbc hl,de
        add hl,de
        jr nc,.b
        ld hl,350
.b:     ld (carx + 2),hl
        ld de,50
        ld bc,348
; HL = x、DE = y、BC = 部品の x。前の位置 (左右 2 ドット) も消えるように 88 ドットで写す
car:    push bc
        dec hl
        dec hl
        ld (clipx),hl
        ld (cmd + 0),hl         ; 背景 -> 作業場所 (272,228)
        ld hl,256
        add hl,de
        ld (cmd + 2),hl
        ld hl,272
        ld (cmd + 4),hl
        ld hl,228
        ld (cmd + 6),hl
        ld hl,88
        ld (cmd + 8),hl
        ld hl,14
        ld (cmd + 10),hl
        ld a,HMMM
        call copy_go
        pop hl
        ld (cmd + 0),hl
        ld hl,498
        ld (cmd + 2),hl
        ld hl,274
        ld (cmd + 4),hl
        ld hl,84
        ld (cmd + 8),hl
        ld a,LMMMT
        call copy_go
        ; 見える所 (100-349) だけ写す
        push de
        ld hl,(clipx)
        ld bc,272
        ld de,100
        or a
        sbc hl,de               ; x - 100
        ld de,88
        jr nc,.l
        ld a,l                  ; 左にはみ出した分 = -(x - 100)
        neg
        ld l,a
        ld h,0
        add hl,bc
        ld b,h
        ld c,l
        ld l,a
        ld a,88
        sub l
        jr z,.no
        jr c,.no
        ld e,a
        ld hl,0
.l:     push de                 ; HL = x - 100、DE = 幅。右端 250 まで
        add hl,de
        ld de,251
        or a
        sbc hl,de
        add hl,de
        jr c,.f
        ld de,250
        or a
        sbc hl,de               ; はみ出した分
        pop de
        ld a,e
        sub l
        jr z,.no
        jr c,.no
        ld e,a
        jr .g
.f:     pop de
.g:     ld (cmd + 0),bc
        ld (cmd + 8),de
        ld hl,228
        ld (cmd + 2),hl
        ld hl,(clipx)
        ld de,100
        or a
        sbc hl,de
        jr nc,.x
        ld hl,0
.x:     add hl,de
        ld (cmd + 4),hl
        pop hl
        ld (cmd + 6),hl
        ld hl,14
        ld (cmd + 10),hl
        ld a,HMMM
        jp copy_go
.no:    pop de
        ret

flames: ld a,(acnt)
        and 7
        ret nz
        ld a,(flamef)
        inc a
        cp 3
        jr c,.f
        xor a
.f:     ld (flamef),a
flame_draw:
        ld a,(flamef)
        ld b,a                  ; 部品の x = 280 + こま * 20
        add a,a
        add a,a
        add a,b
        add a,a
        add a,a
        ld l,a
        ld h,0
        ld de,280
        add hl,de
        ld de,flame_t
        ld b,3
.l:     push bc
        push hl
        ld (cmd + 0),hl
        ld hl,481
        ld (cmd + 2),hl
        ex de,hl
        ld de,cmd + 4
        ld bc,4
        ldir
        ex de,hl
        ld hl,20
        ld (cmd + 8),hl
        ld l,16
        ld (cmd + 10),hl
        ld a,HMMM
        call copy_go
        pop hl
        ld bc,60
        add hl,bc
        pop bc
        djnz .l
        ret
flame_t: dw 124, 68, 146, 76, 348, 72
