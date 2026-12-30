; ---------------------------------------------------------------- 小さな画面の枠
; A = 番号
panel:  ld (page),a
        FILL 98, 8, 410, 140, 0
        FILL 98, 8, 410, 1, 5
        FILL 98, 147, 410, 1, 5
        FILL 98, 8, 2, 140, 5
        FILL 506, 8, 2, 140, 5
        FILL 100, 9, 406, 20, 4
        ret
; 閉じるまで待つ。A = 閉じるキー (ESC と SPACE も)
wait_close:
        or 3
        ld (ckeys),a
.l:     call frame
        jr c,.q
        call read_keys
        ld hl,ckeys
        and (hl)
        jr z,.l
.q:     jp show_main
ckeys:  db 0

; ---------------------------------------------------------------- 履歴 (H)
page_hist:
        ld a,1
        call panel
        KANJI 108, 11, 7, 4, 2, k_hist
        TEXT 248, 16, 6, 4, "HISTORY  LAST 8"
        TEXT 108, 34, 5, 0, "DATE  TIME   DOWN   UP    PING  LOSS"
        ld a,(nrec)
        or a
        jr nz,.any
        KANJI 270, 80, 5, 0, 1, m_none
        jr .w
.any:   ld b,a
        ld c,0
.l:     push bc
        call hist_row
        pop bc
        inc c
        djnz .l
.w:     ld a,4
        jp wait_close

; C = 何番目
hist_row:
        ld a,c
        call rec_ptr
        push hl
        pop iy
        ld a,c                  ; y = 46 + c * 12
        add a,a
        add a,c
        add a,a
        add a,a
        add a,46
        ld (rowy),a
        xor a
        ld (hbg),a
        ld a,c
        or a
        ld c,60h
        jr nz,.nt
        ld a,(rowy)               ; いちばん新しい行だけ地の色を変える
        sub 2
        ld b,a
        ld de,102
        ld hl,402
        ld c,11
        ld a,15
        ld (hbg),a
        call fillr
        ld c,70h
.nt:    push bc
        call lstart
        ld a,(iy + R_MON)
        call l2
        ld a,'/'
        call lchr
        ld a,(iy + R_DAY)
        call l2
        ld a,' '
        call lchr
        ld a,(iy + R_HOUR)
        call l2
        ld a,':'
        call lchr
        ld a,(iy + R_MIN)
        call l2
        pop bc
        ld de,108
        ld a,11
        call .out
        ; 悪い回 (損失 5% 以上、応答 100 ms より上) は赤
        ld a,(iy + R_LOSS)
        cp 5
        ld a,1
        jr nc,.bad
        ld l,(iy + R_PING)
        ld h,(iy + R_PING + 1)
        ld de,101
        or a
        sbc hl,de
        ld a,1
        jr nc,.bad
        xor a
.bad:   ld (hbad),a
        call lstart
        ld l,(iy + R_DOWN)
        ld h,(iy + R_DOWN + 1)
        call ltenth
        ld a,70h
        call .col
        ld de,204
        ld a,5
        call .out
        call lstart
        ld l,(iy + R_UP)
        ld h,(iy + R_UP + 1)
        call ltenth
        ld c,90h
        ld de,254
        ld a,5
        call .out
        call lstart
        ld l,(iy + R_PING)
        ld h,(iy + R_PING + 1)
        call lnum
        ld hl,s_ms
        call lstr
        ld a,0E0h
        call .col
        ld de,300
        ld a,6
        call .out
        call lstart
        ld l,(iy + R_LOSS)
        ld h,0
        call lnum
        ld a,'%'
        call lchr
        ld a,0E0h
        call .col
        ld de,354
        ld a,4
        call .out
        ; 棒 (40 KB/s で 104 ドット)
        ld a,(iy + R_DOWN)
        ld h,(iy + R_DOWN + 1)
        ld l,a
        call .w
        ld a,(rowy)
        ld b,a
        ld c,4
        ld de,394
        ld a,(hbad)
        or a
        ld a,5
        jr z,.b1
        ld a,8
.b1:    call fillr
        ld l,(iy + R_UP)
        ld h,(iy + R_UP + 1)
        call .w
        ld a,(rowy)
        add a,4
        ld b,a
        ld c,3
        ld de,394
        ld a,9
        jp fillr
.w:     ld de,400               ; HL = 0.1KB/s -> HL = 幅 (x 67 / 256)
        or a
        sbc hl,de
        add hl,de
        jr c,.w1
        ld hl,397
.w1:    ld de,67
        call mul16
        ld l,h
        ld h,e
        ret
.col:   ld c,a                  ; 悪い回なら赤
        ld a,(hbad)
        or a
        ret z
        ld c,80h
        ret
.out:   push af                 ; C = 色 (上 4 ビット)
        ld a,(hbg)
        or c
        ld c,a
        ld a,(rowy)
        ld b,a
        pop af
        jp lright
rowy:     db 0
hbg:    db 0
hbad:   db 0

; ---------------------------------------------------------------- 診断 (D)
; 結果: 0 = まだ、1 = OK、2 = NG、3 = 飛ばした
page_diag:
        ld a,2
        call panel
        KANJI 108, 11, 7, 4, 2, k_diag
        TEXT 248, 16, 6, 4, "DIAGNOSIS"
        xor a
        ld (abort),a
        ld hl,d_res
        ld b,5
.z:     ld (hl),a
        inc hl
        djnz .z
        ld hl,0
        ld (d_ms),hl
        ld (d_ms2),hl
        call diag_draw
        ld hl,m_run
        ld de,s_empty
        ld c,4
        call diag_msg
        ; 1 本機
        call net_ok
        ld a,1
        jr nc,.r1
        inc a
.r1:    ld (d_res),a
        call diag_draw
        ld a,(d_res)
        cp 2
        ld hl,m_wifi
        ld de,s_h1
        jp z,.stop
        ; 2 中継機 (ルーター)。PING に答えないルーターもあるので、だめでも先を調べる
        ld hl,ip_gw
        ld b,3
        call pings
        ld a,1
        jr nc,.r2
        inc a
.r2:    ld (d_res + 1),a
        ld hl,(p_ms)
        ld (d_ms),hl
        call diag_draw
        call esc_chk
        jp c,.esc
        ; 3 外部回線
        ld hl,ip_one
        ld b,3
        call pings
        ld a,1
        jr nc,.r3
        inc a
.r3:    ld (d_res + 2),a
        ld hl,(p_ms)
        ld (d_ms2),hl
        call diag_draw
        call esc_chk
        jp c,.esc
        ld a,(d_res + 2)
        cp 2
        jr nz,.dn
        ld a,(d_res + 1)
        cp 2
        ld hl,m_rtr
        ld de,s_h2
        jr z,.stop
        ld hl,m_ext
        ld de,s_h3
        jr .stop
        ; 4 名前解決
.dn:    ld hl,s_host
        call dns
        ld a,1
        jr nc,.r4
        inc a
.r4:    ld (d_res + 3),a
        call diag_draw
        call esc_chk
        jr c,.esc
        ld a,(d_res + 3)
        cp 2
        ld hl,m_dns
        ld de,s_h4
        jr z,.stop
        ; 5 測定先
        call trace
        ld a,1
        jr nc,.r5
        inc a
.r5:    ld (d_res + 4),a
        call diag_draw
        call esc_chk
        jr c,.esc
        ld a,(d_res + 4)
        cp 2
        ld hl,m_srv
        ld de,s_h5
        jr z,.stop
        ld hl,m_ok
        ld de,s_h0
        ld c,2
        jr .msg
.stop:  push hl
        push de
        call esc_chk
        jr c,.esc2
        ld hl,d_res             ; 残りは「飛ばした」
        ld b,5
.sk:    ld a,(hl)
        or a
        jr nz,.sn
        ld (hl),3
.sn:    inc hl
        djnz .sk
        call diag_draw
        pop de
        pop hl
        ld c,15
.msg:   call diag_msg
        ld a,8
        jp wait_close
.esc2:  pop de
        pop hl
.esc:   jp show_main

; HL = 漢字、DE = 英語、C = 地の色
diag_msg:
        push de
        push hl
        ld a,c
        ld (hbg),a
        push af
        ld de,102
        ld b,125
        ld hl,402
        ld c,20
        call fillr
        pop af
        or 70h
        ld c,a
        pop hl
        push bc
        ld de,110
        ld b,127
        ld a,1
        call kstr
        pop bc
        pop hl
        ld de,272
        ld b,132
        jp text

diag_draw:
        ld c,0
.l:     push bc
        call .row
        pop bc
        inc c
        ld a,c
        cp 5
        jr c,.l
        ret
.row:   ld a,c                  ; y = 33 + c * 18
        add a,a
        add a,a
        add a,a
        add a,c
        add a,a
        add a,33
        ld (rowy),a
        ld hl,d_res
        ld b,0
        add hl,bc
        ld a,(hl)
        ld (hbad),a
        ld e,a
        ld d,0
        ld hl,d_col
        add hl,de
        ld a,(hl)
        ld (hbg),a              ; 色
        push bc
        ld a,(rowy)
        add a,3
        ld b,a
        ld c,9
        ld de,112
        ld hl,16
        ld a,(hbg)
        call fillr
        pop bc
        push bc
        ld a,c
        or a
        jr z,.nl
        ld a,(rowy)               ; 上とつなぐ線
        sub 6
        ld b,a
        ld c,9
        ld de,119
        ld hl,2
        ld a,(hbg)
        call fillr
.nl:    pop bc
        push bc
        ld b,0
        ld hl,d_lab
        add hl,bc
        add hl,bc
        ld e,(hl)
        inc hl
        ld d,(hl)
        ex de,hl
        ld a,(rowy)
        ld b,a
        ld c,60h
        ld a,(hbad)
        cp 2
        jr nz,.k
        ld c,80h
.k:     ld de,140
        ld a,1
        call kstr
        ; 相手
        call lstart
        pop bc
        push bc
        ld a,c
        or a
        ld hl,ip_my
        jr z,.ip
        dec a
        ld hl,ip_gw
        jr z,.ip
        dec a
        ld hl,ip_one
        jr z,.ip
        dec a
        ld hl,ip_dns
        jr z,.ip
        ld hl,s_cf
        call lstr
        jr .tx
.ip:    call lip
.tx:    ld a,15
        call lpad
        ld de,228
        call .txt
        ld c,70h
        ld hl,lbuf
        call text
        ; 結果
        call lstart
        ld a,(hbad)
        add a,a
        ld e,a
        ld d,0
        ld hl,d_word
        add hl,de
        ld e,(hl)
        inc hl
        ld d,(hl)
        ex de,hl
        call lstr
        pop bc
        push bc
        ld a,(hbad)
        dec a
        jr nz,.nm
        ld a,c
        ld hl,(d_ms)
        dec a
        jr z,.ms
        ld hl,(d_ms2)
        dec a
        jr nz,.nm
.ms:    push hl
        ld a,' '
        call lchr
        call lchr
        pop hl
        call lnum
        ld hl,s_ms
        call lstr
.nm:    ld a,12
        call lpad
        ld de,370
        call .txt
        ld a,(hbg)
        rlca
        rlca
        rlca
        rlca
        ld c,a
        ld hl,lbuf
        call text
        pop bc
        ret
.txt:   ld a,(rowy)
        add a,4
        ld b,a
        ret
d_col:  db 2, 14, 8, 10
d_lab:  dw k_self, k_rtr, k_ext, k_dns, k_srv
d_word: dw s_empty, s_ok, s_noreply, s_skip
ip_one: db 1, 1, 1, 1
s_ok:   db "OK", 0
s_noreply: db "NO REPLY", 0
s_skip: db "SKIPPED", 0
s_cf:   db "CLOUDFLARE", 0
s_h0:   db "ALL SYSTEMS GO", 0
s_h1:   db "CHECK WI-FI SETTING", 0
s_h2:   db "RESTART THE ROUTER", 0
s_h3:   db "CHECK LINE / ROUTER WAN", 0
s_h4:   db "CHECK DNS / ROUTER RESTART", 0
s_h5:   db "TRY AGAIN LATER", 0

; ---------------------------------------------------------------- 見張り (W): 1 秒に 1 回 1.1.1.1 へ PING
; 3 回続けて返事がなければ「途切れた」と数える。棒は 10 秒ごと (118 本 = 約 20 分)
page_watch:
        ld a,3
        call panel
        KANJI 108, 11, 7, 4, 2, k_watch
        TEXT 248, 16, 6, 4, "WATCH MODE  1.1.1.1"
        TEXT 108, 34, 6, 0, "PING ms"
        TEXT 400, 34, 5, 0, "LAST 20 MIN"
        TEXT 106, 45, 5, 0, "200"
        TEXT 106, 73, 5, 0, "100"
        TEXT 106, 101, 5, 0, "  0"
        KANJI 108, 113, 5, 0, 1, k_el
        KANJI 222, 113, 5, 0, 1, k_cut
        KANJI 328, 113, 5, 0, 1, k_max
        KANJI 412, 113, 5, 0, 1, k_avg
        ld hl,w_sec
        ld de,w_sec + 1
        ld bc,w_ms + 2 - w_sec - 1
        ld (hl),0
        ldir
        xor a
        ld (abort),a
        call watch_lines
        call watch_text
        ld a,(have_tcp)
        or a
        jr nz,.api
        TEXT 110, 135, 8, 0, "NO TCP/IP UNAPI"
        ld a,16
        jp wait_close
.api:   call now
        ld (w_t),hl
.sec:   ; 1 秒の始まり: 送る
        xor a
        ld (w_got),a
        ld hl,ip_one
        ld de,eparm
        ld bc,4
        ldir
        ld a,255
        ld (eparm + 4),a
        ld hl,4358h
        ld (eparm + 5),hl
        ld hl,(pseq)
        inc hl
        ld (pseq),hl
        ld (eparm + 7),hl
        ld hl,32
        ld (eparm + 9),hl
        ld hl,eparm
        ld a,T_ECHO
        call tcall
        call mark
.w:     ld a,(w_got)
        or a
        jr nz,.wt
        ld hl,erecv
        ld a,T_RECHO
        call tcall
        or a
        jr nz,.wt
        ld hl,(erecv + 7)
        ld de,(pseq)
        or a
        sbc hl,de
        jr nz,.wt
        call since
        call fr2ms
        ld (w_ms),hl
        ld a,1
        ld (w_got),a
.wt:    ld a,(w_got)            ; 送ってから 200 ms までは返事だけを待つ (絵を動かすと測り方が粗くなる)
        or a
        jr nz,.fr
        call key_poll
        ld de,12
        call passed
        jr c,.w
.fr:    call frame
        jr c,.end
        ld a,T_WAIT
        call tcall
        call read_keys
        and 13h
        jr nz,.end
        call now                ; 1 秒たったか
        ld de,(w_t)
        or a
        sbc hl,de
        ld de,60
        or a
        sbc hl,de
        jr c,.w
        ld hl,(w_t)
        add hl,de
        ld (w_t),hl
        call watch_sec
        call watch_text
        jp .sec
.end:   jp show_main

; 1 秒分のまとめ
watch_sec:
        ld hl,w_sec
        inc (hl)
        ld a,(hl)
        cp 60
        jr c,.t
        ld (hl),0
        ld hl,w_min
        inc (hl)
        ld a,(hl)
        cp 60
        jr c,.t
        ld (hl),0
        ld hl,w_hour
        inc (hl)
.t:     ld a,(w_got)
        or a
        jr z,.lost
        ld hl,(w_ms)
        ld de,(w_sum)
        add hl,de
        ld (w_sum),hl
        jr nc,.c
        ld hl,(w_sum + 2)
        inc hl
        ld (w_sum + 2),hl
.c:     ld hl,(w_cnt)
        inc hl
        ld (w_cnt),hl
        ld hl,(w_ms)
        ld de,(w_csum)
        add hl,de
        ld (w_csum),hl
        ld hl,w_cok
        inc (hl)
        ld hl,w_state
        bit 0,(hl)
        jr z,.nb
        ld (hl),0               ; 戻った
        ld hl,w_back
        call get_hms
.nb:    ld hl,0
        ld (w_run),hl
        jr .col
.lost:  ld hl,(w_run)
        inc hl
        ld (w_run),hl
        ld a,h
        or a
        jr nz,.on
        ld a,l
        cp 3
        jr c,.col
        jr nz,.on
        ld hl,(w_cuts)          ; 3 回目 = 途切れた
        inc hl
        ld (w_cuts),hl
        ld a,1
        ld (w_state),a
        ld (w_hasl),a
        ld hl,w_lost
        call get_hms
.on:    ld a,1
        ld (w_cbad),a
        ld hl,(w_run)
        ld de,(w_max)
        or a
        sbc hl,de
        add hl,de
        jr c,.col
        ld (w_max),hl
.col:   ld hl,w_ccnt
        inc (hl)
        ld a,(hl)
        cp WCOL_SEC
        ret c
        ld (hl),0
        ; 棒 1 本: 0 = なし、1-200 = ms、254 = 返事なし (途切れとまでは数えない)、255 = 途切れ
        ld a,(w_cbad)
        or a
        ld a,255
        jr nz,.put
        ld a,(w_cok)
        or a
        ld b,254
        jr z,.pb
        ld e,a
        ld d,0
        ld hl,(w_csum)
        ld (d32),hl
        ld hl,0
        ld (d32 + 2),hl
        call div32
        ld hl,(d32)
        ld b,200
        ld a,h
        or a
        jr nz,.pb
        ld a,l
        cp 200
        jr nc,.pb
        or a
        jr nz,.put
        inc a
        jr .put
.pb:    ld a,b
.put:   push af
        xor a
        ld (w_cbad),a
        ld (w_cok),a
        ld h,a
        ld l,a
        ld (w_csum),hl
        ld a,(w_ncol)
        cp NCOL
        jr c,.add
        ld hl,w_cols + 1        ; いっぱいなら左へ送って描き直す
        ld de,w_cols
        ld bc,NCOL - 1
        ldir
        pop af
        ld (w_cols + NCOL - 1),a
        jp watch_graph
.add:   ld e,a
        ld d,0
        ld hl,w_cols
        add hl,de
        inc a
        ld (w_ncol),a
        pop af
        ld (hl),a
        ld c,e
        jp watch_col

get_hms:
        push hl
        ld c,2Ch
        call BDOS               ; H = 時、L = 分、D = 秒
        ex de,hl                ; D = 時、E = 分、H = 秒
        ld a,h
        pop hl
        ld (hl),d
        inc hl
        ld (hl),e
        inc hl
        ld (hl),a
        ret

watch_graph:
        FILL 140, 48, 356, 57, 0
        call watch_lines
        ld c,0
.l:     push bc
        call watch_col
        pop bc
        inc c
        ld a,c
        cp NCOL
        jr c,.l
        ret
watch_lines:
        ld b,48
.l:     push bc
        ld de,140
        ld hl,356
        ld c,1
        ld a,4
        call fillr
        pop bc
        ld a,b
        add a,14
        ld b,a
        cp 105
        jr c,.l
        ret
; C = 何本目
watch_col:
        ld b,0
        ld hl,w_cols
        add hl,bc
        ld a,(hl)
        or a
        ret z
        ld hl,142               ; x = 142 + c * 3
        add hl,bc
        add hl,bc
        add hl,bc
        ex de,hl
        cp 254
        jr nc,.bad
        ld c,14
        cp 100
        jr c,.g
        ld c,6
.g:     push bc                 ; 高さ = ms * 56 / 200 ≒ ms * 72 / 256
        push de
        ld l,a
        ld h,0
        ld de,72
        call mul16
        pop de
        ld a,h
        or a
        jr nz,.h
        inc a
.h:     pop bc
        ld h,a
        ld a,c
        ld c,h
        push af
        ld a,104
        sub c
        ld b,a
        ld hl,2
        pop af
        jp fillr
.bad:   ld c,8                  ; 途切れ = 赤い帯、返事なし = 上に印だけ
        jr z,.mk
        push de
        ld b,48
        ld c,56
        ld hl,3
        ld a,15
        call fillr
        pop de
.mk:    ld b,48
        ld c,2
        ld hl,3
        ld a,8
        jp fillr

watch_text:
        call lstart
        ld a,(w_hour)
        call l2
        ld a,':'
        call lchr
        ld a,(w_min)
        call l2
        ld a,':'
        call lchr
        ld a,(w_sec)
        call l2
        ld de,148
        call .t
        call lstart
        ld hl,(w_cuts)
        call lnum
        ld a,4
        call lpad
        ld de,278
        ld bc,117 << 8 | 80h
        ld hl,lbuf
        call text
        call lstart
        ld hl,(w_max)
        call lnum
        ld a,'s'
        call lchr
        ld a,5
        call lpad
        ld de,368
        call .t
        call lstart
        ld hl,(w_cnt)
        ld a,h
        or l
        jr z,.na
        ex de,hl
        ld hl,(w_sum)
        ld (d32),hl
        ld hl,(w_sum + 2)
        ld (d32 + 2),hl
        call div32
        ld hl,(d32)
        call lnum
        ld hl,s_ms
        call lstr
.na:    ld a,5
        call lpad
        ld de,452
        call .t
        ld a,(w_hasl)
        or a
        ret z
        FILL 102, 133, 402, 2, 15
        FILL 102, 143, 402, 2, 15
        FILL 102, 135, 8, 8, 15
        FILL 446, 135, 58, 8, 15
        call lstart
        ld hl,s_lost
        call lstr
        ld hl,w_lost
        call .hms
        ld a,(w_state)
        or a
        jr nz,.still
        ld hl,s_back
        call lstr
        ld hl,w_back
        call .hms
.still: ld a,42
        call lpad
        ld de,110
        ld bc,135 << 8 | 7Fh
        ld hl,lbuf
        jp text
.t:     ld bc,117 << 8 | 70h
        ld hl,lbuf
        jp text
.hms:   ld a,(hl)
        inc hl
        call l2
        ld a,':'
        call lchr
        ld a,(hl)
        inc hl
        call l2
        ld a,':'
        call lchr
        ld a,(hl)
        jp l2
s_lost: db "LAST LOST ", 0
s_back: db "  RECOVERED ", 0
