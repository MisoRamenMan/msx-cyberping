; ---------------------------------------------------------------- 測定 (SPACE)
set_none:
        ld hl,0FFFFh
        ld (r_down),hl
        ld (r_up),hl
        ret
; A = 看板 1、段階の文字を出し、PC からの依頼にも答える -> Cy=1: やめる
        macro STAGE s_t
        ld hl,s_t
        call stage_to
        jp c,scan_abort
        endm
stage_to:
        ld a,1
        call set_sign
        call aq_poll
        jr nc,.n
        ld a,1
        ld (want_quit),a
        ld (abort),a
.n:     jp esc_chk

scan:   xor a
        ld (abort),a
        ld (p_have),a
        ld (p_bars),a
        call set_none
        call draw_speed
        call draw_leds
        STAGE st_link
        ld a,(have_tcp)
        or a
        ld hl,st_noapi
        jp z,scan_err
        call net_ok
        ld hl,st_nowifi
        jp c,scan_err
        call draw_info
        STAGE st_ping
        ld hl,ip_gw
        ld b,10
        call pings
        call quality
        call draw_leds
        call draw_info
        STAGE st_router
        call router
        call draw_info
        STAGE st_dns
        ld hl,s_host
        call dns
        ld hl,st_edns
        jp c,scan_err
        STAGE st_trace
        call trace
        ld hl,st_esrv
        jp c,scan_err
        call draw_info
        STAGE st_down
        call download
        ld hl,st_edown
        jp c,scan_err
        call draw_speed
        STAGE st_up
        call upload
        ld hl,st_eup
        jp c,scan_err
        call draw_speed
        call log_add
        call build_town
        call drops_off
        xor a
        ld hl,st_done
        jp set_sign
scan_abort:
        call tcp_end
        xor a
        ld hl,st_stop
        jp set_sign
scan_err:
        push hl
        call tcp_end
        pop hl
        ld a,(abort)
        or a
        jr nz,scan_abort
        ld a,2
        jp set_sign

; 外部 IP・測定拠点
trace:  ld hl,ip_srv
        ld de,80
        call tcp_open
        ret c
        ld hl,http_trace
        call tcp_puts
        jp c,.x
        call recv_all
.x:     push af
        call tcp_end
        pop af
        ret c
        call http200
        scf
        ret nz
        ld hl,BUF
        ld de,s_ipeq
        call find
        ret c
        ld de,ip_wan
        ld b,15
        call field
        ld hl,BUF
        ld de,s_colo
        call find
        jr c,.ok
        ld de,srvname
        push hl
        ld bc,3
        ldir
        pop hl
        ld de,s_nrt
        call find3
        ld de,s_tokyo
        jr z,.nm
        ld de,s_hnd
        call find3
        ld de,s_tokyo
        jr z,.nm
        ld de,s_kix
        call find3
        ld de,s_osaka
        jr z,.nm
        xor a                   ; ほかは空港の記号のまま
        ld (srvname + 3),a
        jr .ok
.nm:    ex de,hl
        ld de,srvname
        call aq_strcpy
.ok:    or a
        ret
find3:  push hl
        ld b,3
.l:     ld a,(de)
        cp (hl)
        jr nz,.e
        inc hl
        inc de
        djnz .l
.e:     pop hl
        ret

; 下り: はじめのデータが届いてから 8 秒 (または終わりまで) の量を測る -> Cy=1: だめ
download:
        ld hl,ip_srv
        ld de,80
        call tcp_open
        ret c
        ld hl,http_down
        call tcp_puts
        jp c,.ng
        call zero_bytes
        call mark
.first: ld de,BUF
        ld hl,BUFSZ
        call tcp_rcv
        jp c,.ng
        ld a,b
        or c
        jr nz,.go
        call nwait
        jp c,.ng
        ld de,480
        call passed
        jr c,.first
        jp .ng
.go:    push bc
        call http200
        pop bc
        jp nz,.ng
        call mark               ; ここから測る (はじめのかたまりは数えない)
        ld hl,0
        ld (lastshow),hl
.l:     ld de,BUF
        ld hl,BUFSZ
        call tcp_rcv
        jr c,.end
        ld a,b
        or c
        jr z,.idle
        call add_bytes
.idle:  call esc_chk
        jr c,.ng
        ld a,b
        or c
        jr nz,.t
        ld a,T_WAIT
        call tcall
.t:     ld hl,r_down
        call show_live
        ld de,DL_FRAMES
        call passed
        jr c,.l
.end:   call since
        call rate
        ld a,h
        or l
        jr z,.ng                ; 1 バイトも来なかった
        ld (r_down),hl
        call tcp_end
        or a
        ret
.ng:    call tcp_end
        call set_none
        scf
        ret

zero_bytes:
        ld hl,0
        ld (bytes),hl
        ld (bytes + 2),hl
        ret
add_bytes:                      ; BC を足す (BC は残す)
        ld hl,(bytes)
        add hl,bc
        ld (bytes),hl
        ret nc
        ld hl,(bytes + 2)
        inc hl
        ld (bytes + 2),hl
        ret
; 測定中の数字 (0.5 秒ごと)。HL = r_down / r_up
show_live:
        push hl
        call since
        ld de,(lastshow)
        push hl
        or a
        sbc hl,de
        ld de,30
        sbc hl,de
        pop hl
        pop de
        ret c
        ld (lastshow),hl
        push de
        call rate
        pop de
        ex de,hl
        ld (hl),e
        inc hl
        ld (hl),d
        ld a,l                  ; どちらの数字か (HL = r_down + 1 か r_up + 1)
        cp low (r_up + 1)
        jp z,draw_up
        jp draw_down

; 上り: UL_SIZE を送り、返事が来るまでを測る。10 秒を超えたらそこまでの量で出す
upload: ld hl,ip_srv
        ld de,80
        call tcp_open
        ret c
        ld hl,http_up
        call tcp_puts
        jp c,.ng
        ld hl,BUF               ; 中身は 'C' だけ
        ld de,BUF + 1
        ld bc,1023
        ld (hl),'C'
        ldir
        call zero_bytes
        ld hl,UL_SIZE / 512
        ld (upleft),hl
        call mark
        ld hl,0
        ld (lastshow),hl
.l:     ld hl,BUF
        ld bc,512
        call tcp_send
        jp c,.ng
        ld bc,512
        call add_bytes
        call esc_chk
        jp c,.ng
        ld hl,r_up
        call show_live
        ld de,UL_FRAMES
        call passed
        jr nc,.cut
        ld hl,(upleft)
        dec hl
        ld (upleft),hl
        ld a,h
        or l
        jr nz,.l
.reply: ld de,BUF               ; 返事 = 全部届いた印
        ld hl,64
        call tcp_rcv
        jr c,.ng
        ld a,b
        or c
        jr nz,.got
        call nwait
        jr c,.ng
        ld de,UL_FRAMES + 480
        call passed
        jr c,.reply
        jr .ng
.got:   call since
        push hl
        call http200
        pop hl
        jr nz,.ng
        jr .calc
.cut:   call since
.calc:  call rate
        ld (r_up),hl
        call tcp_end
        or a
        ret
.ng:    call tcp_end
        ld hl,0FFFFh
        ld (r_up),hl
        scf
        ret

s_host: db "speed.cloudflare.com", 0
http_trace: db "GET /cdn-cgi/trace HTTP/1.1", 13, 10, "Host: speed.cloudflare.com", 13, 10
        db "User-Agent: CYBERPING", 13, 10, "Connection: close", 13, 10, 13, 10, 0
http_down: db "GET /__down?bytes=1000000 HTTP/1.1", 13, 10, "Host: speed.cloudflare.com", 13, 10
        db "User-Agent: CYBERPING", 13, 10, "Connection: close", 13, 10, 13, 10, 0
http_up: db "POST /__up HTTP/1.1", 13, 10, "Host: speed.cloudflare.com", 13, 10
        db "User-Agent: CYBERPING", 13, 10, "Content-Type: text/plain", 13, 10
        db "Content-Length: 98304", 13, 10, "Connection: close", 13, 10, 13, 10, 0
s_ipeq: db 10, "IP=", 0
s_colo: db 10, "COLO=", 0
s_nrt:  db "NRT"
s_hnd:  db "HND"
s_kix:  db "KIX"
s_tokyo: db "TOKYO", 0
s_osaka: db "OSAKA", 0
st_link: db "LINK", 0
st_ping: db "PING", 0
st_router: db "ROUTER", 0
st_dns: db "DNS", 0
st_trace: db "SERVER", 0
st_down: db "DOWN", 0
st_up:  db "UP", 0
st_done: db "DONE", 0
st_stop: db "STOPPED", 0
st_noapi: db "NO UNAPI", 0
st_nowifi: db "NO WI-FI", 0
st_edns: db "NG DNS", 0
st_esrv: db "NG SERV", 0
st_edown: db "NG DOWN", 0
st_eup: db "NG UP", 0
