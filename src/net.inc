; ---------------------------------------------------------------- TCP/IP UNAPI (ERA Launcher の sdlink.asm と同じ呼び方)
find_tcp:
        ld a,(HOKVLD)
        rrca
        jr nc,.no
        call .arg
        xor a
        ld b,a
        ld de,2222h
        call EXTBIO
        ld a,b
        or a
        jr z,.no
        call .arg
        ld a,1
        ld de,2222h
        call EXTBIO             ; -> A = スロット、B = セグメント (FFh = ROM)、HL = 入口
        ld (tslot),a
        ld (tent),hl
        ld a,h
        cp 0C0h
        jr nc,.ok
        ld a,b
        inc a
        jr nz,.no
.ok:    ei
        or a
        ret
.no:    ei
        scf
        ret
.arg:   ld hl,s_tcpip
        ld de,ARG
        ld bc,7
        ldir
        ret
s_tcpip: db "TCP/IP", 0

; A = 番号、B C DE HL = 入力 -> A B C DE HL (IX) = 出力。IX IY はこわれる
tcall:  ld (tfn),a
        ld a,(tent + 1)
        cp 0C0h
        jr nc,.p3
        ld iy,(tslotw)
        ld ix,(tent)
        ld a,(tfn)
        call CALSLT
        ei
        ret
.p3:    ld a,(tfn)
        push hl
        ld hl,(tent)
        ex (sp),hl
        ret

; 1 フレーム待つ (通信の間の待ち)。ESC で Cy=1
nwait:  ei
        halt
        ld a,T_WAIT
        call tcall
        jp esc_chk

; IP・マスク・ゲートウェイ・DNS
net_info:
        ld a,(have_tcp)
        or a
        ret z
        ld b,1
        ld de,ip_my
        call .g
        ld b,3
        ld de,ip_mask
        call .g
        ld b,4
        ld de,ip_gw
        call .g
        ld b,5
        ld de,ip_dns
.g:     push de
        ld a,T_IPINFO
        call tcall
        pop bc
        or a
        ret nz
        ld a,l
        ld (bc),a
        inc bc
        ld a,h
        ld (bc),a
        inc bc
        ld a,e
        ld (bc),a
        inc bc
        ld a,d
        ld (bc),a
        ret
; つながっているか -> Cy=1: つながっていない (IP がない・状態が Closed)
net_ok: ld a,(have_tcp)
        or a
        scf
        ret z
        call net_info
        ld hl,(ip_my)
        ld a,h
        or l
        scf
        ret z
        ld a,T_NETSTATE
        call tcall
        or a
        jr nz,.ok               ; 状態がわからないときは IP があればよしとする
        ld a,b
        or a
        scf
        ret z
.ok:    or a
        ret

; ---------------------------------------------------------------- PING
; HL = 相手の IP。1 回送って 1 秒まで待つ -> Cy=0: HL = フレーム数、Cy=1: 返事なし (または ESC)
ping1:  ld de,eparm
        ld bc,4
        ldir
        ld a,255
        ld (eparm + 4),a
        ld hl,4357h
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
        or a
        jr nz,.ng               ; (mark は A を変えない)
.w:     ld hl,erecv
        ld a,T_RECHO
        call tcall
        or a
        jr nz,.nd
        ld hl,(erecv + 7)       ; 前の PING への遅れた返事は捨てる
        ld de,(pseq)
        or a
        sbc hl,de
        jr nz,.w
        call since
        or a
        ret
.nd:    call esc_chk
        ret c
        ld de,60
        call passed
        jr c,.w
        scf
        ret
.ng:    call nwait              ; 送れないときも 1 秒待つ (続けて送りすぎないように)
        ret c
        ld de,60
        call passed
        jr c,.ng
        scf
        ret

; HL = 相手、B = 回数 -> p_*。はじめの 3 回に返事がなければそこでやめる。1 回も返らなければ Cy=1
pings:  push hl
        xor a
        ld (p_n),a
        ld (p_ok),a
        ld h,a
        ld l,a
        ld (p_sum),hl
        ld (p_max),hl
        ld (p_ms),hl
        dec hl
        ld (p_min),hl
        pop hl
.l:     push bc
        push hl
        call ping1
        jr c,.lost
        ld (p_sum + 0),hl
        pop de
        push de
        ld de,(p_tot)
        add hl,de
        ld (p_tot),hl
        ld hl,p_ok
        inc (hl)
        ld hl,(p_sum)
        ld de,(p_min)
        or a
        sbc hl,de
        add hl,de
        jr nc,.m1
        ld (p_min),hl
.m1:    ld de,(p_max)
        or a
        sbc hl,de
        add hl,de
        jr c,.lost
        ld (p_max),hl
.lost:  ld hl,p_n
        inc (hl)
        pop hl
        pop bc
        ld a,(abort)
        or a
        jr nz,.end
        ld a,(p_n)
        cp 3
        jr nz,.c
        ld a,(p_ok)
        or a
        jr z,.end
.c:     push bc
        push hl
        ld b,6                  ; 少し間をあける
.g:     push bc
        call nwait
        pop bc
        djnz .g
        pop hl
        pop bc
        djnz .l
.end:   ; 損失 %
        ld a,(p_n)
        ld e,a
        ld d,0
        ld a,(p_ok)
        ld l,a
        ld a,e
        sub l
        ld l,a
        ld h,0
        push de
        ld de,100
        call mul16
        ld (d32),hl
        ld (d32 + 2),de
        pop de
        call div32
        ld a,(d32)
        ld (p_loss),a
        ld a,(p_ok)
        or a
        jr z,.zero
        ; 平均 ms = 合計 * 50 / (3 * 回数)
        ld e,a
        add a,a
        add a,e
        ld c,a
        push bc
        ld hl,(p_tot)
        ld de,50
        call mul16
        ld (d32),hl
        ld (d32 + 2),de
        pop bc
        ld e,c
        ld d,0
        call div32
        ld hl,(d32)
        ld de,8                 ; 送るのはフレームの始まりなので、平均で半フレーム短く出る分
        add hl,de
        ld (p_ms),hl
        ld hl,0
        ld (p_tot),hl
        or a
        ret
.zero:  ld hl,0
        ld (p_tot),hl
        scf
        ret
p_tot:  dw 0

; 品質の本数: 5 から、平均が 30/80/200 ms を超えるごと、ゆれ (最大 - 最小) が 6 フレーム (100 ms) 以上、
;  損失が 1% / 20% 以上で 1 本ずつ減らす。返事があれば 1 本は残す
quality:
        ld a,1
        ld (p_have),a
        ld a,(p_ok)
        or a
        jr z,.s
        ld c,5
        ld hl,(p_ms)
        ld de,31
        call .d
        ld de,81
        call .d
        ld de,201
        call .d
        ld hl,(p_max)
        ld de,(p_min)
        or a
        sbc hl,de
        ld de,6
        call .d
        ld a,(p_loss)
        ld l,a
        ld h,0
        ld de,1
        call .d
        ld de,20
        call .d
        ld a,c
        or a
        jr z,.k1
        jp p,.s
.k1:    ld a,1
.s:     ld (p_bars),a
        ret
.d:     or a
        sbc hl,de
        add hl,de
        ret c
        dec c
        ret

; ---------------------------------------------------------------- 名前解決: HL = 名前 -> Cy=0: ip_srv
dns:    ld b,0
        ld a,T_DNSQ
        call tcall
        or a
        scf
        ret nz
        call mark
.w:     call nwait
        ret c
        ld b,0
        ld a,T_DNSS
        call tcall
        or a
        scf
        ret nz
        ld a,b
        cp 2
        jr z,.ok
        or a
        scf
        ret z
        ld de,480
        call passed
        jr c,.w
        scf
        ret
.ok:    ld (ip_srv),hl
        ld (ip_srv + 2),de
        or a
        ret

; ---------------------------------------------------------------- TCP
; HL = IP、DE = ポート。つなぐ (8 秒まで) -> Cy=1: だめ
tcp_open:
        ld (tparm + 4),de
        ld de,tparm
        ld bc,4
        ldir
        ld hl,0FFFFh
        ld (tparm + 6),hl
        ld hl,0
        ld (tparm + 8),hl
        ld (tparm + 10),hl
        ld (tparm + 11),hl
        xor a
        ld (conn),a
        ld hl,tparm
        ld a,T_OPEN
        call tcall
        or a
        scf
        ret nz
        ld a,b
        ld (conn),a
        call mark
.w:     call tstate
        jr c,.ng
        cp 4
        ret z                   ; ESTABLISHED (Cy=0)
        cp 7
        ret z
        jr nc,.ng
        call nwait
        jr c,.ng
        ld de,480
        call passed
        jr c,.w
.ng:    call tcp_end
        scf
        ret
; -> A = 状態、HL = 届いているバイト数。Cy=1: 接続がない
tstate: ld a,(conn)
        ld b,a
        ld hl,0
        ld a,T_STATE
        call tcall
        or a
        scf
        ret nz
        ld a,b
        or a
        ret
tcp_end:
        ld a,(conn)
        or a
        ret z
        ld b,a
        ld a,T_ABORT
        call tcall
        xor a
        ld (conn),a
        ret
; HL = データ、BC = 長さ (出し口がいっぱいなら 5 秒まで待つ) -> Cy=1: だめ
tcp_send:
        ld (sptr),hl
        ld (slen),bc
        call now
        ld (st0),hl
.r:     ld a,(conn)
        ld b,a
        ld de,(sptr)
        ld hl,(slen)
        ld c,1                  ; PUSH
        ld a,T_SEND
        call tcall
        or a
        ret z
        cp ERR_BUFFER
        scf
        ret nz
        call nwait
        ret c
        call now
        ld de,(st0)
        or a
        sbc hl,de
        ld de,300
        sbc hl,de
        jr c,.r
        scf
        ret
sptr:   dw 0
slen:   dw 0
st0:    dw 0
; 文字列 HL (0 で終わる) を送る
tcp_puts:
        push hl
        ld bc,0
.n:     ld a,(hl)
        or a
        jr z,.e
        inc hl
        inc bc
        jr .n
.e:     pop hl
        jr tcp_send
; DE へ HL バイトまで受け取る -> BC = 受け取った数 (0 = いまはない)、Cy=1: もう来ない
tcp_rcv:
        ld a,(conn)
        ld b,a
        ld a,T_RCV
        call tcall
        or a
        jr nz,.e
        ld a,b
        or c
        jr z,.z
        or a
        ret
.e:     cp ERR_NODATA
        scf
        ret nz
.z:     call tstate
        ld bc,0
        ret c
        cp 4
        ret z                   ; まだ来る (Cy=0)
        ld a,h
        or l
        ret nz                  ; 切れたが残りがある
        scf
        ret

; 相手の返事を BUF にためる (相手が切るか、BUF がいっぱいか、4 秒来なくなるまで)。最後に 0。Cy=1: 何も来ない
recv_all:
        ld hl,BUF
        ld (rxend),hl
        ld hl,BUFSZ - 1
        ld (rxleft),hl
        call mark
.l:     ld de,(rxend)
        ld hl,(rxleft)
        ld a,h
        or l
        jr z,.done
        call tcp_rcv
        jr c,.done
        ld a,b
        or c
        jr z,.none
        ld hl,(rxend)
        add hl,bc
        ld (rxend),hl
        ld hl,(rxleft)
        or a
        sbc hl,bc
        ld (rxleft),hl
        call mark
        jr .l
.none:  call nwait
        jr c,.done
        ld de,240
        call passed
        jr c,.l
.done:  ld hl,(rxend)
        ld (hl),0
        ld de,BUF
        or a
        sbc hl,de
        ret nz
        scf
        ret
; BUF が "HTTP/1.x 200" で始まるか -> Z
http200:
        ld hl,BUF + 9
        ld a,(hl)
        cp '2'
        ret nz
        inc hl
        ld a,(hl)
        cp '0'
        ret nz
        inc hl
        ld a,(hl)
        cp '0'
        ret

; HL から DE (大文字の文字列) を探す (大文字と小文字は同じとみなす) -> Cy=0: HL = その後ろ
find:   ld a,(hl)
        or a
        scf
        ret z
        push hl
        push de
.c:     ld a,(de)
        or a
        jr z,.hit
        ld b,a
        ld a,(hl)
        cp 'a'
        jr c,.u
        cp 'z' + 1
        jr nc,.u
        sub 32
.u:     cp b
        jr nz,.no
        inc hl
        inc de
        jr .c
.no:    pop de
        pop hl
        inc hl
        jr find
.hit:   pop de
        pop de
        or a
        ret
; HL から、空白より小さい文字か '<' の前まで DE へ (B 文字まで、ASCII 以外は '?')。最後に 0
field:  ld a,(hl)
        cp ' '
        jr c,.e
        cp '<'
        jr z,.e
        cp 127
        jr c,.p
        ld a,'?'
.p:     ld (de),a
        inc hl
        inc de
        djnz field
.e:     xor a
        ld (de),a
        ret

; ---------------------------------------------------------------- ルーターの機種 (UPnP)
; ゲートウェイの 1900 番に聞き、返事の LOCATION の説明 (XML) から会社名と機種名を取る。
;  つなぐ相手は返事の番地ではなく、いつもゲートウェイ
router: ld a,(rhave)
        or a
        ret nz
        ld hl,0FFFFh
        ld b,0
        ld a,T_UOPEN
        call tcall
        or a
        ret nz
        ld a,b
        ld (uconn),a
        ld hl,ip_gw
        ld de,uparm
        ld bc,4
        ldir
        ld hl,1900
        ld (uparm + 4),hl
        ld hl,ssdp_end - ssdp
        ld (uparm + 6),hl
        ld b,2                  ; 2 回まで聞く
.try:   push bc
        ld a,(uconn)
        ld b,a
        ld hl,ssdp
        ld de,uparm
        ld a,T_USEND
        call tcall
        call mark
.w:     ld a,(uconn)
        ld b,a
        ld hl,BUF
        ld de,1000
        ld a,T_URCV
        call tcall
        or a
        jr z,.got
        call nwait
        jr c,.fail
        ld de,150
        call passed
        jr c,.w
        pop bc
        djnz .try
        push bc
.fail:  pop bc
        call .cl
        scf
        ret
.got:   pop de                  ; BC = 届いた長さ (1000 より長くても 1000 まで)
        ld hl,1000
        or a
        sbc hl,bc
        jr nc,.len
        ld bc,1000
.len:   ld hl,BUF
        add hl,bc
        ld (hl),0
        call .cl
        ld hl,BUF
        ld de,s_loc
        call find
        ret c
        ld de,s_http
        call find               ; "http://" の後ろ
        ret c
.h:     ld a,(hl)               ; ポートを探す
        cp '/'
        ld de,80
        jr z,.path
        cp ' '
        ret c
        inc hl
        cp ':'
        jr nz,.h
        ld de,0
.n:     ld a,(hl)
        sub '0'
        jr c,.path
        cp 10
        jr nc,.path
        push hl
        ld h,d
        ld l,e
        add hl,hl
        add hl,hl
        add hl,de
        add hl,hl
        ld e,a
        ld d,0
        add hl,de
        ex de,hl
        pop hl
        inc hl
        jr .n
.path:  ld (rport),de
        ld de,rpath
        ld b,62
        call field
        ld hl,ip_gw
        ld de,(rport)
        call tcp_open
        ret c
        ld hl,s_get
        call tcp_puts
        ld hl,rpath
        call tcp_puts
        ld hl,s_get2            ; Host: <ゲートウェイ>:<ポート>
        call tcp_puts
        call lstart
        ld hl,ip_gw
        call lip
        ld a,':'
        call lchr
        ld hl,(rport)
        call lnum
        ld hl,lbuf
        call tcp_puts
        ld hl,s_get3
        call tcp_puts
        call recv_all
        push af
        call tcp_end
        pop af
        ret c
        call http200
        scf
        ret nz
        ; 会社名 + 空白 + 機種名。13 文字に入らなければ機種名だけ
        ld hl,BUF
        ld de,s_mname
        call find
        ret c
        ld de,rmodel
        ld b,16
        call field
        ld hl,BUF
        ld de,s_mfr
        call find
        jr c,.only
        ld de,rname
        ld b,16
        call field              ; DE = 最後の 0
        ld hl,rname
        call slen_a
        ld c,a
        ld hl,rmodel
        call slen_a
        add a,c
        cp 13
        jr nc,.only
        ld a,c
        or a
        jr z,.only
        ld a,' '
        ld (de),a
        inc de
        jr .cp
.only:  ld de,rname
.cp:    ld hl,rmodel
        call aq_strcpy
        ld a,(rmodel)
        or a
        scf
        ret z
        ld a,1
        ld (rhave),a
        or a
        ret
.cl:    ld a,(uconn)
        ld b,a
        ld a,T_UCLOSE
        jp tcall
slen_a: xor a
        push hl
.l:     inc (hl)
        dec (hl)
        jr z,.e
        inc hl
        inc a
        jr .l
.e:     pop hl
        ret
uconn:  db 0
rmodel: ds 17, 0
ssdp:   db "M-SEARCH * HTTP/1.1", 13, 10, "HOST: 239.255.255.250:1900", 13, 10
        db "MAN: ", 34, "ssdp:discover", 34, 13, 10, "MX: 1", 13, 10
        db "ST: urn:schemas-upnp-org:device:InternetGatewayDevice:1", 13, 10, 13, 10
ssdp_end:
s_loc:  db "LOCATION:", 0
s_http: db "HTTP://", 0
s_mname: db "<MODELNAME>", 0
s_mfr:  db "<MANUFACTURER>", 0
s_get:  db "GET ", 0
s_get2: db " HTTP/1.1", 13, 10, "Host: ", 0
s_get3: db 13, 10, "Connection: close", 13, 10, 13, 10, 0
