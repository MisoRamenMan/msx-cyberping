; ===========================================================================
;  CPING.BIN  -  CYBERPING: ESERAMair のネット環境を見る (MSX2 以上 / VRAM 128KB / SCREEN 7)
;
;  ESERAMair (FW v1.4 から) の TCP/IP UNAPI で、IP・ルーターの応答と機種・外部 IP・下り/上りの速さを調べる。
;    SPACE 測定  H 履歴  D 診断  W 見張り  I 外部 IP を隠す  ESC 戻る・終わる
;  起動: CLEAR 200,&H8FFF : BLOAD "CPING.BIN",R   (同じディスクに CPING.DAT = 街の絵と部品)
;
;  メモリ: 9000h- プログラム、BUF (C100h から 4KB)、変数は D600h より下
;  VRAM : ページ 0 = 表示 (0-211)、212-255 = ビルの後ろの背景・車を重ねる作業場所
;         ページ 1 = 雨と数字のない街 (256-467)、468-511 = 部品 (CPING.DAT をそのまま置く)
; ===========================================================================
CHGMOD      equ 005Fh
CHPUT       equ 00A2h
NEWKEY      equ 0FBE5h
KILBUF      equ 0156h
CALSLT      equ 001Ch
MSXVER      equ 002Dh
BDOS        equ 0F37Dh
DISKVE      equ 0F323h
ARG         equ 0F847h
MODE        equ 0FAFCh
HOKVLD      equ 0FB20h
JIFFY       equ 0FC9Eh
SCRMOD      equ 0FCAFh
RG8SAV      equ 0FFE7h
RG9SAV      equ 0FFE8h
EXTBIO      equ 0FFCAh

T_IPINFO    equ 2
T_NETSTATE  equ 3
T_ECHO      equ 4
T_RECHO     equ 5
T_DNSQ      equ 6
T_DNSS      equ 7
T_UOPEN     equ 8
T_UCLOSE    equ 9
T_USEND     equ 11
T_URCV      equ 12
T_OPEN      equ 13
T_ABORT     equ 15
T_STATE     equ 16
T_SEND      equ 17
T_RCV       equ 18
T_WAIT      equ 29
ERR_NODATA  equ 3
ERR_BUFFER  equ 13

LOAD        equ 9000h
BUF         equ 0C100h      ; 4KB (ファイルと通信の受け渡し)
BUFSZ       equ 4096
VARS        equ BUF + BUFSZ + 16
VARMAX      equ 0D600h      ; SD Mapper を挿したときの上限より下

DL_FRAMES   equ 480         ; 下りは 8 秒で切る
UL_FRAMES   equ 600         ; 上りは長くても 10 秒
UL_SIZE     equ 98304       ; 上りで送る量 (http_up の Content-Length と同じ)
WCOL_SEC    equ 10          ; 見張りの棒 1 本 = 10 秒
NCOL        equ 118
NDROP       equ 26
NREC        equ 8
RECSZ       equ 12

; 測定の記録 (RECSZ バイト)
R_MON       equ 0
R_DAY       equ 1
R_HOUR      equ 2
R_MIN       equ 3
R_DOWN      equ 4           ; 0.1 KB/s
R_UP        equ 6
R_PING      equ 8           ; ms
R_LOSS      equ 10          ; %
R_FLAG      equ 11          ; bit0 = あり

        macro FILL f_x, f_y, f_w, f_h, f_c
        call fill_i
        dw f_x, f_y, f_w, f_h
        db f_c
        endm
        macro COPY c_sx, c_sy, c_dx, c_dy, c_w, c_h, c_cmd
        call copy_i
        dw c_sx, c_sy, c_dx, c_dy, c_w, c_h
        db c_cmd
        endm
        macro TEXT t_x, t_y, t_c, t_bg, t_s
        call text_i
        dw t_x
        db t_y, t_c << 4 | t_bg, t_s, 0
        endm
        macro KANJI k_x, k_y, k_c, k_bg, k_w, k_s
        ld hl,k_s
        ld de,k_x
        ld b,k_y
        ld c,k_c << 4 | k_bg
        ld a,k_w
        call kstr
        endm
HMMM        equ 0D0h
LMMMT       equ 098h        ; LMMM TIMP (色 0 は写さない)

        org LOAD - 7
        output "build/CPING.BIN"
        db 0FEh
        dw LOAD, prog_end - 1, start

start:
        ; スタックは BASIC のものをそのまま使う (CLEAR で 8FFFh より下にある)
        ld hl,VARS
        ld de,VARS + 1
        ld bc,var_end - VARS - 1
        ld (hl),0
        ldir
        ld (save_sp),sp         ; (変数を消した後で)
        ld a,(MSXVER)
        or a
        jr z,.nov
        ld a,(MODE)
        and 6
        cp 4
        jr z,.vok
.nov:   ld hl,s_novram
        call puts
        ld sp,(save_sp)
        ret
.vok:   ld hl,(DISKVE)
        ld (old_diskve),hl
        ld hl,diskve_ptr
        ld (DISKVE),hl
        ld a,(SCRMOD)
        ld (orig_mode),a
        call aq_init
        ld a,7
        call CHGMOD
        di
        ld a,(RG8SAV)
        or 2                    ; スプライトなし
        ld b,a
        ld c,8
        call wrvdp
        ld a,(RG9SAV)
        or 80h                  ; 212 ライン
        ld b,a
        ld c,9
        call wrvdp
        ld bc,7
        call wrvdp
        ei
        ld hl,pal_data
        call set_pal
        FILL 0, 0, 512, 212, 0
        TEXT 208, 100, 6, 0, "NOW LOADING"
        call load_dat
        jr nc,.lok
        call scr_back
        ld hl,s_nodat
        call puts
        jp leave
.lok:   ; ビルのうしろの背景を取っておく (雨や数字と同じように、ページ 0 の画面の外へ)
        COPY 100, 351, 0, 212, 262, 44, HMMM
        call log_load
        call set_none
        call anim_init
        call find_tcp
        ld a,1
        jr nc,.tcp
        xor a
.tcp:   ld (have_tcp),a
        call net_info
        call show_main
        call scan

; ---------------------------------------------------------------- いつもの画面
main:
        call frame
        ld a,(want_quit)
        or a
        jp nz,quit
        call read_keys
        bit 0,a
        jp nz,quit
        bit 1,a
        jr nz,.scan
        bit 2,a
        jr nz,.hist
        bit 3,a
        jr nz,.diag
        bit 4,a
        jr nz,.watch
        bit 5,a
        jr z,main
        ld a,(hide_ip)
        xor 1
        ld (hide_ip),a
        call draw_info
        jr main
.scan:  call scan
        jr main
.hist:  call page_hist
        jr main
.diag:  call page_diag
        jr main
.watch: call page_watch
        jr main

; 1 フレーム待つ (雨などを動かし、PC からの依頼を見る) -> Cy=1: PC から終わらせる依頼
frame:
        ei
        halt
        call anim
        ld a,(log_dirty)
        or a
        call nz,log_save
        call aq_tick
        ret nc
        ld a,1
        ld (want_quit),a
        ret

quit:
.w:     call key_state
        bit 0,a
        jr nz,.w
        call scr_back
leave:
        ld hl,(old_diskve)
        ld (DISKVE),hl
        call KILBUF
        ei
        ld sp,(save_sp)
        ret

scr_back:
        call vdp_wait
        ld a,(RG8SAV)
        ld b,a
        ld c,8
        call wrvdp
        ld a,(orig_mode)
        call CHGMOD
        ld hl,std_pal
        jp set_pal

; ディスクのエラーで BASIC に落ちないようにする (AirFrame と同じ)
diskve_ptr: dw disk_err
disk_err:
        ld c,0                  ; 無視 (BDOS がエラーを返す)
        ret

puts:   ld a,(hl)
        or a
        ret z
        call CHPUT
        inc hl
        jr puts

; ---------------------------------------------------------------- キー
; いま押されているキー -> A: bit0 ESC, 1 SPACE, 2 H, 3 D, 4 W, 5 I
;  BIOS の割り込みが書く NEWKEY の表を読む (押されている = 0)
key_state:
        push hl
        push bc
        ld c,0
        ld hl,NEWKEY + 7
        bit 2,(hl)
        jr nz,.k1
        set 0,c
.k1:    inc hl
        bit 0,(hl)
        jr nz,.k2
        set 1,c
.k2:    ld hl,NEWKEY + 3
        bit 5,(hl)
        jr nz,.k3
        set 2,c
.k3:    bit 1,(hl)
        jr nz,.k4
        set 3,c
.k4:    bit 6,(hl)
        jr nz,.k5
        set 5,c
.k5:    inc hl
        inc hl
        bit 4,(hl)
        jr nz,.k6
        set 4,c
.k6:    ld a,c
        pop bc
        pop hl
        ret
; 新しく押されたキーを覚えておく (描いている間の短い押しも逃さないように、あちこちから呼ぶ)
key_poll:
        push hl
        push bc
        call key_state
        ld b,a
        ld hl,kprev
        ld a,(hl)
        cpl
        and b
        ld (hl),b
        ld hl,klatch
        or (hl)
        ld (hl),a
        pop bc
        pop hl
        ret
; 新しく押されたキー -> A (読んだら忘れる)
read_keys:
        call key_poll
        ld a,(klatch)
        push af
        xor a
        ld (klatch),a
        pop af
        ret
; 通信を待つ間に ESC が押されたら Cy=1 (abort も立てる)
esc_chk:
        ld a,(abort)
        or a
        jr nz,.y
        call key_poll
        ld a,(klatch)
        rrca
        ret nc
        xor a
        ld (klatch),a
        inc a
        ld (abort),a
.y:     scf
        ret

; ---------------------------------------------------------------- 時間
; HL = JIFFY
now:    di
        ld hl,(JIFFY)
        ei
        ret
; (t0) からのフレーム数 -> HL
since:  call now
        push de
        ld de,(t0)
        or a
        sbc hl,de
        pop de
        ret
mark:   call now
        ld (t0),hl
        ret
; (t0) から DE フレーム過ぎたら Cy=0 (NC)
passed: call since
        or a
        sbc hl,de
        ret

; HL フレーム -> HL ms (x 50 / 3)
fr2ms:  ld de,50
        call mul16              ; DE:HL
        ld (d32),hl
        ld (d32 + 2),de
        ld de,3
        call div32
        ld hl,(d32)
        ret

; HL x DE -> DE:HL
mul16:  ld b,h
        ld c,l
        ld hl,0
        ld a,16
.l:     add hl,hl
        rl e
        rl d
        jr nc,.n
        add hl,bc
        jr nc,.n
        inc de
.n:     dec a
        jr nz,.l
        ret
; (d32) / DE -> (d32)、あまり HL (DE は 7FFFh まで、0 なら商は全部 1)
div32:  ld hl,0
        ld b,32
.l:     push hl
        ld hl,d32
        sla (hl)
        inc hl
        rl (hl)
        inc hl
        rl (hl)
        inc hl
        rl (hl)
        pop hl
        adc hl,hl
        or a
        sbc hl,de
        jr nc,.one
        add hl,de
        jr .n
.one:   push hl
        ld hl,d32
        inc (hl)
        pop hl
.n:     djnz .l
        ret

; 速さ: (bytes) を (t0) から HL フレームで送り受けした -> HL = 0.1 KB/s
;  = bytes / 1024 * 10 * 60 / フレーム = (bytes / 128) * 75 / フレーム
rate:   ld a,h
        or l
        jr nz,.nz
        inc hl
.nz:    push hl
        ld hl,(bytes + 1)       ; bytes / 256
        ld a,(bytes)
        rlca                    ; Cy = bytes の bit7
        adc hl,hl               ; bytes / 128 (8MB まで)
        ld de,75
        call mul16
        ld (d32),hl
        ld (d32 + 2),de
        pop de
        call div32
        ld hl,(d32 + 2)
        ld a,h
        or l
        ld hl,(d32)
        ret z
        ld hl,9990
        ret

; ---------------------------------------------------------------- 数字と文字列
; HL -> nbuf に 10 進 (前の 0 は出さない)。HL = nbuf で返る
u16str: ld de,nbuf
        ld (nptr),de
        ld c,0
        ld de,10000
        call .d
        ld de,1000
        call .d
        ld de,100
        call .d
        ld de,10
        call .d
        ld a,l
        add a,'0'
        ld hl,(nptr)
        ld (hl),a
        inc hl
        ld (hl),0
        ld (nptr),hl
        ld hl,nbuf
        ret
.d:     ld b,'0' - 1
.s:     inc b
        or a
        sbc hl,de
        jr nc,.s
        add hl,de
        ld a,b
        cp '0'
        jr nz,.p
        bit 0,c
        ret z
.p:     set 0,c
        push hl
        ld hl,(nptr)
        ld (hl),b
        inc hl
        ld (nptr),hl
        pop hl
        ret
; 行を組み立てる: (lp) に書き足す
lstart: push hl
        ld hl,lbuf
        ld (lp),hl
        ld (hl),0
        pop hl
        ret
lchr:   push hl
        ld hl,(lp)
        ld (hl),a
        inc hl
        ld (hl),0
        ld (lp),hl
        pop hl
        ret
lstr:   ld a,(hl)
        or a
        ret z
        call lchr
        inc hl
        jr lstr
lnum:   call u16str
        jr lstr
; A を 2 けたで
l2:     ld b,'0' - 1
.s:     inc b
        sub 10
        jr nc,.s
        add a,10 + '0'
        ld c,a
        ld a,b
        call lchr
        ld a,c
        jr lchr
; 0.1 単位の HL を "29.8" と書き足す
ltenth: ld (d32),hl
        ld hl,0
        ld (d32 + 2),hl
        ld de,10
        call div32
        ld a,l
        push af
        ld hl,(d32)
        call lnum
        ld a,'.'
        call lchr
        pop af
        add a,'0'
        jr lchr
; IP (HL の 4 バイト) を書き足す
lip:    ld b,4
.l:     push bc
        push hl
        ld l,(hl)
        ld h,0
        call lnum
        pop hl
        pop bc
        inc hl
        dec b
        ret z
        ld a,'.'
        call lchr
        jr .l
; lbuf を A 文字まで空白で埋める / 切る
lpad:   ld b,a
        ld hl,lbuf
.l:     ld a,(hl)
        or a
        jr z,.z
        inc hl
        djnz .l
        ld (hl),0
        ret
.z:     ld (hl),' '
        inc hl
        djnz .z
        ld (hl),0
        ret
; lbuf を右寄せで A 文字の幅にして出す: DE = x、B = y、C = 色
lright: push de
        push bc
        ld b,a
        ld hl,lbuf
        ld c,0
.n:     ld a,(hl)
        or a
        jr z,.e
        inc hl
        inc c
        jr .n
.e:     ld a,b
        sub c
        pop bc
        pop de
        jr c,.t
        jr z,.t
.sp:    push af
        ld a,' '
        call putc
        pop af
        dec a
        jr nz,.sp
.t:     ld hl,lbuf
        jp text

        include "vdp.inc"
        include "scene.inc"
        include "net.inc"
        include "scan.inc"
        include "pages.inc"
        include "file.inc"
        include "airdeskq.inc"

s_novram: db "CYBERPING: MSX2 / VRAM 128KB", 13, 10, 0
s_nodat:  db "CYBERPING: CPING.DAT ?", 13, 10, 0
std_pal:  db 0,0, 0,0, 11h,6, 33h,7, 17h,1, 27h,3, 51h,1, 27h,6
          db 71h,1, 73h,3, 61h,6, 64h,6, 11h,4, 65h,2, 55h,5, 77h,7
        include "../build/assets.inc"
prog_end:
        assert prog_end < BUF
        outend

; ---------------------------------------------------------------- 変数
        org VARS
save_sp:    ds 2
old_diskve: ds 2
orig_mode:  ds 1
kprev:      ds 1
klatch:     ds 1
abort:      ds 1
want_quit:  ds 1
have_tcp:   ds 1
hide_ip:    ds 1
page:       ds 1            ; 0 = 街、1 = 履歴、2 = 診断、3 = 見張り
t0:         ds 2
d32:        ds 4
bytes:      ds 4
nbuf:       ds 7
nptr:       ds 2
lp:         ds 2
lbuf:       ds 48
cmd:        ds 15           ; VDP の R32-R46
tcol:       ds 4            ; 2 ドット分の色 (00 01 10 11)
kw:         ds 1
chbuf:      ds 256
; 通信
tslotw:     ds 1
tslot:      ds 1
tent:       ds 2
tfn:        ds 1
conn:       ds 1
tparm:      ds 13
eparm:      ds 11
erecv:      ds 11
uparm:      ds 8
pseq:       ds 2
ip_my:      ds 4
ip_mask:    ds 4
ip_gw:      ds 4
ip_dns:     ds 4
ip_srv:     ds 4
ip_wan:     ds 16           ; 文字列
srvname:    ds 7
rname:      ds 34
rhave:      ds 1
rport:      ds 2
rpath:      ds 64
rxend:      ds 2
rxleft:     ds 2
; PING のまとめ
p_n:        ds 1
p_ok:       ds 1
p_sum:      ds 2
p_min:      ds 2
p_max:      ds 2
p_ms:       ds 2
p_loss:     ds 1
p_bars:     ds 1
p_have:     ds 1
; 結果
r_down:     ds 2            ; 0FFFFh = まだ
r_up:       ds 2
upleft:     ds 4
lastshow:   ds 2
; 動き
acnt:       ds 1
seed:       ds 2
drops:      ds NDROP * 4    ; x (2), y, 出ている
carx:       ds 4
clipx:      ds 2
clipw:      ds 2
flamef:     ds 1
; 履歴
nrec:       ds 1
recs:       ds RECSZ * NREC
newrec:     ds RECSZ
log_dirty:  ds 1
fcb:        ds 37
; 見張り
w_sec:      ds 2
w_min:      ds 1
w_hour:     ds 1
w_t:        ds 2
w_cuts:     ds 2
w_run:      ds 2            ; 続けて返事がない回数
w_max:      ds 2
w_sum:      ds 4
w_cnt:      ds 2
w_state:    ds 1            ; bit0 = 途切れている
w_lost:     ds 3
w_back:     ds 3
w_hasl:     ds 1
w_ccnt:     ds 1
w_csum:     ds 2
w_cok:      ds 1
w_cbad:     ds 1
w_ncol:     ds 1
w_cols:     ds NCOL
w_got:      ds 1
w_ms:       ds 2
d_res:      ds 5
d_ms:       ds 2
d_ms2:      ds 2
var_end:
        assert var_end < VARMAX
