; V, the graphics driver of the game for VGA cards. The launcher loads it and puts it on interrupt 60h.
CODE    segment word public 'CODE'
        assume cs:CODE
        org     0
driver_head:
        jmp     driver_start

; The game calls interrupt 60h with the number of a function in AH.
driver_call:
        sti
        push    bx
        xor     bh, bh
        mov     bl, ah
        shl     bl, 1
        jmp     word ptr cs:calls[bx]
calls   dw      video_start, video_stop, pixel_set, color_mode_set
        dw      rect_fill, picture_size, sprite_convert, sprite_put
        dw      unused_08, palette_set, mouse, line_draw
        dw      page_draw_set, page_show_set, nothing_0e, sprite_mirror
        dw      sprite_flip, split_set, view_draw, rect_get
        dw      rect_put, settings_get, joystick_read, sprite_recolor
        dw      nothing_18, pixel_get, nothing_1a, rows_scroll
        dw      page_copy, columns_scroll, rect_copy, sprite_put_cut

; 00h: starts a picture mode. AL = mode: 3 is 320 x 400, 5 is 512 x 224, 6 is 320 x 240 and all others 320 x 200,
; always in 256 colors with the memory split into four planes ("mode X"). With bit 7 the memory is not cleared.
; Returns AX = 020dh, BX = rows, CX = columns.
; Note: mode 5 changes only the sizes. The card stays at 320 columns.
video_start:
        pop     bx
        mov     byte ptr cs:memory_keep, al
        and     cs:memory_keep, 80h
        and     al, 7fh
        mov     byte ptr cs:mode, al
        mov     cs:split_row, 0c8h
        mov     word ptr cs:row_bytes, 50h
        mov     word ptr cs:page_segment, 0a000h
        mov     cs:page_draw, 0
        mov     cs:color_mode, 0
        mov     word ptr cs:page_size, 400h
        mov     cs:row_shift, 4
        mov     cs:row_shift_2, 2
        call    memory_clear
        cmp     byte ptr cs:mode, 3
        jne     mode_check
        mov     word ptr cs:page_size, 800h
mode_check:
        mov     ah, 0fh
        int     10h
        cmp     al, 13h
        je      mode_ready
        mov     ax, 13h
        int     10h
mode_ready:
        mov     dx, 3ceh
        mov     ah, byte ptr cs:color_mode
        mov     al, 3
        out     dx, ax
        cmp     byte ptr cs:mode, 6
        jne     start_usual
        jmp     start_240
start_usual:
        mov     dx, 3c4h
        mov     al, 4
        out     dx, al
        inc     dx
        in      al, dx
        and     al, 0f7h
        or      al, 4
        out     dx, al
        mov     dx, 3ceh
        mov     al, 5
        out     dx, al
        inc     dx
        in      al, dx
        and     al, 0efh
        out     dx, al
        dec     dx
        mov     al, 6
        out     dx, al
        inc     dx
        in      al, dx
        and     al, 0fdh
        out     dx, al
        call    memory_clear
        mov     dx, 3d4h
        mov     al, 9
        out     dx, al
        inc     dx
        in      al, dx
        cmp     byte ptr cs:mode, 3
        jne     lines_double
        and     al, 0e0h
        jmp     short lines_send
lines_double:
        mov     al, 41h
lines_send:
        out     dx, al
        dec     dx
        mov     al, 14h
        out     dx, al
        inc     dx
        in      al, dx
        and     al, 0bfh
        out     dx, al
        dec     dx
        mov     al, 17h
        out     dx, al
        inc     dx
        in      al, dx
        or      al, 40h
        out     dx, al
        xor     bx, bx
        call    start_send
        mov     cx, 0ffh
        call    split_send
        cmp     byte ptr cs:mode, 5
        jne     size_usual
        mov     word ptr cs:page_size, 0e80h
        mov     bx, 0e0h
        mov     cx, 200h
        jmp     short size_check
size_usual:
        mov     bx, 0c8h
        mov     cx, 140h
size_check:
        cmp     byte ptr cs:mode, 3
        jne     size_known
        shl     bx, 1
size_known:
        mov     word ptr cs:rows, bx
        mov     ax, 20dh
        mov     cs:memory_keep, 0
        iret

; 320 x 240.
start_240:
        mov     dx, 3c4h
        mov     ax, 604h
        out     dx, ax
        mov     ax, 100h
        out     dx, ax
        mov     dx, 3c2h
        mov     al, 0e3h
        out     dx, al
        mov     dx, 3c4h
        mov     ax, 300h
        out     dx, ax
        mov     dx, 3d4h
        mov     al, 11h
        out     dx, al
        inc     dx
        in      al, dx
        and     al, 7fh
        out     dx, al
        dec     dx
        mov     si, offset timing
        mov     cx, timing_count
timing_send:
        mov     ax, word ptr cs:[si]
        out     dx, ax
        inc     si
        inc     si
        loop    timing_send
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        call    memory_clear
        xor     bx, bx
        call    start_send
        mov     cx, 0ffh
        call    split_send
        mov     word ptr cs:page_size, 4b0h
        mov     bx, 0f0h
        mov     cx, 140h
        mov     word ptr cs:rows, bx
        mov     ax, 20dh
        mov     cs:memory_keep, 0
        iret

; 01h: back to text.
video_stop:
        call    memory_clear
        mov     ax, 3
        int     10h
        pop     bx
        iret
        even

; 02h: sets the point in row DX, column CX to the color AL.
pixel_set:
        push    ax
        call    address_find
        mov     dx, 3ceh
        mov     ah, cl
        mov     al, 4
        out     dx, ax
        mov     ah, 1
        shl     ah, cl
        mov     al, 2
        mov     dx, 3c4h
        out     dx, ax
        mov     dx, 3ceh
        mov     ah, byte ptr cs:color_mode
        mov     al, 3
        out     dx, ax
        mov     al, byte ptr es:[bx]
        pop     ax
        mov     byte ptr es:[bx], al
        mov     ax, 3
        out     dx, ax
        pop     bx
        iret

; 19h: returns the color of the point in row DX, column CX.
pixel_get:
        call    address_find
        mov     ah, cl
        mov     al, 4
        mov     dx, 3ceh
        out     dx, ax
        mov     al, byte ptr es:[bx]
        xor     ah, ah
        pop     bx
        iret

; 03h: how new colors are joined with those on the screen. AL = 0: replaced, 1: and, 2: or, 3: exclusive or.
color_mode_set:
        xor     bx, bx
        mov     bl, al
        shl     bl, 1
        jmp     word ptr cs:modes[bx]
modes   dw      color_replace, color_and, color_or, color_xor
color_replace:
        xor     bl, bl
        mov     byte ptr cs:color_mode, bl
        pop     bx
        iret
color_and:
        mov     bl, 8
        mov     byte ptr cs:color_mode, bl
        pop     bx
        iret
color_or:
        mov     bl, 10h
        mov     byte ptr cs:color_mode, bl
        pop     bx
        iret
color_xor:
        mov     bl, 18h
        mov     byte ptr cs:color_mode, bl
        pop     bx
        iret
        even

; Nothing to fill.
fill_nothing:
        iret
        even

; 04h: fills BX rows and SI columns with the color AL, from row DX, column CX.
rect_fill:
        pop     bx
        cmp     bx, 0
        je      fill_nothing
        cmp     si, 0
        je      fill_nothing
        push    di
        push    si
        push    ax
        push    bx
        mov     ax, dx
        mov     bx, cx
        call    address_find
        mov     dh, 0fh
        shl     dh, cl
        xor     ch, ch
        dec     si
        xor     cl, 3
        sub     si, cx
        jb      fill_narrow
        je      fill_narrow
        dec     si
        mov     cx, si
        and     cx, 3
        sub     si, cx
        xor     cl, 3
        mov     dl, 0f0h
        sar     dl, cl
        not     dl
        shr     si, 1
        shr     si, 1
        jmp     short fill_edges_known
fill_narrow:
        add     si, 3
        mov     cx, si
        xor     cl, 3
        mov     dl, 0f0h
        sar     dl, cl
        not     dl
        and     dh, dl
        xor     dl, dl
        xor     si, si
fill_edges_known:
        mov     di, word ptr cs:row_bytes
        sub     di, si
        dec     di
        cmp     dl, 0
        je      fill_start
        dec     di
fill_start:
        pop     cx
        push    dx
        mov     dx, 3ceh
        mov     ah, byte ptr cs:color_mode
        mov     al, 3
        out     dx, ax
        cmp     ah, 0
        je      fill_replace
        pop     dx
        pop     ax
        mov     ch, al
fill_row:
        push    dx
        mov     ax, dx
        mov     dx, 3c4h
        mov     al, 2
        out     dx, ax
        mov     ah, byte ptr es:[bx]
        mov     byte ptr es:[bx], ch
        inc     bx
        cmp     si, 0
        je      fill_right
        mov     ax, 0ff02h
        out     dx, ax
        mov     ax, si
fill_byte:
        mov     ah, byte ptr es:[bx]
        mov     byte ptr es:[bx], ch
        inc     bx
        dec     al
        jne     fill_byte
fill_right:
        pop     dx
        cmp     dl, 0
        je      fill_row_end
        push    dx
        mov     ax, dx
        mov     ah, al
        mov     dx, 3c4h
        mov     al, 2
        out     dx, ax
        mov     ah, byte ptr es:[bx]
        mov     byte ptr es:[bx], ch
        inc     bx
        pop     dx
fill_row_end:
        add     bx, di
        dec     cl
        jne     fill_row
        mov     dx, 3ceh
        mov     ax, 3
        out     dx, ax
        pop     si
        pop     di
        iret

; The full width of the screen: all rows at once.
fill_all:
        mov     bp, ax
        mov     ax, 0ff02h
        out     dx, ax
        mov     ax, word ptr cs:row_bytes
        mul     si
        mov     cx, ax
        shr     cx, 1
        mov     ax, bp
        rep stosw
        pop     bp
        pop     si
        pop     di
        iret

; Filling when the old colors are replaced.
fill_replace:
        pop     dx
        pop     ax
        mov     ah, al
        push    bp
        xchg    si, cx
        mov     bp, di
        mov     di, bx
        mov     bx, dx
        mov     dx, 3c4h
        or      bp, bp
        jne     fill_replace_row
        cmp     bx, 0f0fh
        je      fill_all
fill_replace_row:
        push    si
        push    cx
        mov     si, ax
        mov     ah, bh
        mov     al, 2
        out     dx, ax
        mov     ax, si
        stosb
        mov     ax, 0ff02h
        out     dx, ax
        mov     ax, si
        cmp     cx, 0
        je      fill_replace_right
        shr     cx, 1
        rep stosw
        adc     cx, cx
        rep stosb
fill_replace_right:
        cmp     bl, 0
        je      fill_replace_row_end
        mov     ah, bl
        mov     al, 2
        out     dx, ax
        mov     ax, si
        stosb
fill_replace_row_end:
        add     di, bp
        pop     cx
        pop     si
        dec     si
        jne     fill_replace_row
        pop     bp
        pop     si
        pop     di
        iret
        even

; 05h: returns the bytes that DH x DL x CX x 8 points take. Unless BH = ffh, CX is added, one byte for each picture.
picture_size:
        pop     bx
        mov     al, dh
        mul     dl
        mul     cx
        shl     ax, 1
        shl     ax, 1
        shl     ax, 1
        cmp     bh, 0ffh
        je      picture_size_end
        add     ax, cx
picture_size_end:
        iret
        even

; 06h: changes a picture from one byte after the other (DS:SI) into four planes. ES:DI = sprites, DX = number of the picture,
; CX = its size, AL = see-through color, ffh for none.
sprite_convert:
        push    ax
        mov     ax, word ptr es:[di]
        mul     dx
        add     ax, 7
        add     di, ax
        pop     ax
        cmp     al, 0ffh
        je      convert_start
        mov     byte ptr es:[di], al
        inc     di
convert_start:
        shr     cx, 1
        shr     cx, 1
        mov     ax, cx
        dec     ax
convert_four:
        mov     bx, di
        mov     dl, 4
convert_point:
        movsb
        add     di, ax
        dec     dl
        jne     convert_point
        mov     di, bx
        inc     di
        dec     cx
        jne     convert_four
        pop     bx
        iret

; 07h: draws the picture DX of the sprites ES:SI in row CX, column BX.
sprite_put:
        pop     bx
        push    si
        push    di
        push    ds
        push    dx
        mov     ax, es
        mov     ds, ax
        mov     dx, cx
        mov     cx, bx
        call    address_find
        mov     di, bx
        pop     dx
        mov     al, 2
        mov     ah, 11h
        shl     ah, cl
        push    ax
        xor     ah, ah
        mov     al, byte ptr [si + 4]
        push    ax
        mov     al, byte ptr [si + 5]
        push    ax
        mov     al, byte ptr [si + 6]
        push    ax
        mov     ax, word ptr [si]
        mul     dx
        add     ax, 7
        add     si, ax
        pop     bx
        test    bl, 80h
        jne     put_see_through
        pop     bx
        pop     cx
        shl     bx, 1
        mov     dx, word ptr cs:row_bytes
        sub     dx, bx
        shr     bx, 1
        pop     ax
        push    bp
        mov     bp, dx
        cld
        mov     dx, 3c4h
        out     dx, ax
        mov     bh, 4
put_plane:
        push    di
        push    cx
        mov     dl, cl
        xor     ch, ch
put_row:
        mov     cl, bl
        rep movsw
        add     di, bp
        dec     dl
        jne     put_row
        pop     cx
        pop     di
        dec     bh
        je      put_end
        rol     ah, 1
        adc     di, 0
        mov     dx, 3c4h
        out     dx, ax
        jmp     put_plane
put_end:
        pop     bp
        pop     ds
        pop     di
        pop     si
        iret

; With a see-through color.
put_see_through:
        pop     bx
        pop     cx
        shl     bx, 1
        mov     dx, word ptr cs:row_bytes
        sub     dx, bx
        pop     ax
        push    bp
        mov     bp, dx
        mov     bh, byte ptr [si]
        inc     si
        mov     dx, 3c4h
        out     dx, ax
        mov     word ptr cs:kept, cx
        mov     dl, 4
see_through_plane:
        push    di
        mov     dh, cl
        xor     ch, ch
see_through_row:
        mov     cl, bl
see_through_point:
        cmp     byte ptr [si], bh
        je      see_through_skip
        movsb
        loop    see_through_point
        jmp     short see_through_row_end
see_through_skip:
        inc     di
        inc     si
        loop    see_through_point
see_through_row_end:
        add     di, bp
        dec     dh
        jne     see_through_row
        mov     cx, word ptr cs:kept
        pop     di
        dec     dl
        je      see_through_end
        rol     ah, 1
        adc     di, 0
        push    dx
        mov     dx, 3c4h
        out     dx, ax
        pop     dx
        jmp     see_through_plane
see_through_end:
        pop     bp
        pop     ds
        pop     di
        pop     si
        iret

; Never reached.
put_unused:
        pop     bx
        pop     bx
        pop     ds
        pop     di
        pop     si
        iret

; 1fh: draws a part of a picture. As 07h, and DS:DI = six words: columns left out on the left and right, rows, columns and so on.
sprite_put_cut:
        pop     bx
        push    si
        push    di
        push    ds
        push    dx
        mov     cs:has_gap, 0
        mov     cs:planes_skip, 0
        mov     ax, word ptr [di]
        shr     ax, 1
        shr     ax, 1
        mov     word ptr cs:skip_left, ax
        mov     ax, word ptr [di + 2]
        shr     ax, 1
        shr     ax, 1
        mov     word ptr cs:skip_right, ax
        mov     ax, word ptr [di + 4]
        mov     word ptr cs:cut_rows, ax
        mov     ax, word ptr [di + 6]
        add     ax, 3
        shr     ax, 1
        shr     ax, 1
        mov     word ptr cs:skip_row, ax
        mov     ax, word ptr [di + 8]
        and     ax, 3
        mov     byte ptr cs:part, al
        mov     ax, word ptr [di + 8]
        cmp     ax, 0
        je      cut_gap_keep
        mov     cs:has_gap, 1
        shr     ax, 1
        shr     ax, 1
cut_gap_keep:
        mov     word ptr cs:gap, ax
        mov     ax, word ptr [di + 0ah]
        add     al, byte ptr cs:part
        shr     ax, 1
        shr     ax, 1
        jne     cut_bytes_keep
        mov     ax, 1
        cmp     byte ptr cs:has_gap, 1
        je      cut_bytes_keep
        mov     ax, 4
        sub     ax, word ptr [di + 0ah]
        mov     byte ptr cs:planes_skip, al
        dec     word ptr cs:skip_row
        mov     ax, 1
cut_bytes_keep:
        mov     word ptr cs:cut_bytes, ax
        mov     ax, word ptr [di + 6]
        and     ax, 3
        mov     byte ptr cs:part, al
        mov     ax, es
        mov     ds, ax
        mov     dx, cx
        mov     cx, bx
        call    address_find
        mov     di, bx
        pop     dx
        mov     al, 2
        mov     ah, 11h
        add     cl, 4
        sub     cl, byte ptr cs:part
        and     cl, 3
        shl     ah, cl
        push    ax
        mov     ax, word ptr [si]
        push    ax
        mov     cl, byte ptr [si + 6]
        mul     dx
        add     ax, 7
        add     si, ax
        mov     dh, 0ffh
        test    cl, 80h
        jne     cut_color_read
        jmp     short cut_start
cut_color_read:
        mov     dh, byte ptr [si]
        inc     si
cut_start:
        mov     cs:planes_left, 4
        pop     bx
        shr     bx, 1
        shr     bx, 1
        pop     ax
        mov     dl, byte ptr cs:planes_skip
cut_plane_skip:
        cmp     dl, 0
        je      cut_draw
        add     si, bx
        dec     dl
        dec     byte ptr cs:planes_left
        shl     ah, 1
        and     ah, 1
        jne     cut_plane_skip
        mov     ah, 1
        jmp     cut_plane_skip
cut_draw:
        mov     bh, dh
        mov     cx, word ptr cs:cut_rows
        mov     dx, word ptr cs:row_bytes
        sub     dx, word ptr cs:cut_bytes
        sub     dx, word ptr cs:gap
        push    bp
        mov     bp, dx
        mov     dx, 3c4h
        out     dx, ax
        mov     word ptr cs:kept, cx
        mov     dl, byte ptr cs:planes_left
cut_plane:
        push    di
        mov     dh, cl
        add     si, word ptr cs:skip_left
cut_row:
        mov     cx, word ptr cs:cut_bytes
        add     si, word ptr cs:skip_row
cut_point:
        cmp     byte ptr [si], bh
        je      cut_point_skip
        movsb
        loop    cut_point
        jmp     short cut_row_end
cut_point_skip:
        inc     di
        inc     si
        loop    cut_point
cut_row_end:
        mov     cx, word ptr cs:gap
        add     di, cx
        add     si, cx
        add     di, bp
        dec     dh
        jne     cut_row
        mov     cx, word ptr cs:kept
        pop     di
        add     si, word ptr cs:skip_right
        dec     dl
        je      cut_end
        rol     ah, 1
        jae     cut_plane_next
        mov     ah, 1
        inc     di
        cmp     word ptr cs:skip_row, 0
        je      cut_gap_check
        dec     word ptr cs:skip_row
        dec     bp
        dec     di
        cmp     byte ptr cs:has_gap, 0
        je      cut_bytes_more
        inc     word ptr cs:gap
        jmp     short cut_plane_next
cut_bytes_more:
        inc     word ptr cs:cut_bytes
        jmp     short cut_plane_next
cut_gap_check:
        cmp     byte ptr cs:has_gap, 0
        je      cut_plane_next
        inc     word ptr cs:gap
        dec     word ptr cs:cut_bytes
        je      cut_end
cut_plane_next:
        push    dx
        mov     dx, 3c4h
        out     dx, ax
        pop     dx
        jmp     cut_plane
cut_end:
        pop     bp
        pop     ds
        pop     di
        pop     si
        iret

; Never reached.
cut_unused:
        pop     bx
        pop     bx
        pop     ds
        pop     di
        pop     si
        iret

; 08h: keeps DL. Nothing reads it.
unused_08:
        mov     byte ptr cs:unused_byte, dl
        pop     bx
        iret

; 09h: sets CX bytes of the palette, from color AL on, from DS:DX. Waits for the retrace after each 64 colors.
palette_set:
        push    si
        mov     si, dx
        mov     dx, 3c8h
        out     dx, al
        mov     dx, 3c9h
palette_part:
        mov     bl, 0c0h
        call    retrace_wait
palette_byte:
        lodsb
        out     dx, al
        dec     cx
        je      palette_end
        dec     bl
        jne     palette_byte
        jmp     palette_part
palette_end:
        pop     si
        pop     bx
        iret

; 0ah: passed on to the mouse driver, with AL as its function.
mouse:
        pop     bx
        xor     ah, ah
        int     33h
        iret
        even

; 0bh: draws a line in the color AL from row DX, column CX to row DI, column SI.
line_draw:
        pop     bx
        push    bp
        push    ax
        push    di
        push    si
        push    dx
        push    cx
        mov     bp, sp
        sub     sp, 6
        mov     dx, 3ceh
        mov     ah, byte ptr cs:color_mode
        mov     al, 3
        out     dx, ax
        mov     si, word ptr cs:row_bytes
        mov     cx, word ptr [bp + 4]
        sub     cx, word ptr [bp]
        je      line_down
        jns     line_to_right
        neg     cx
        mov     bx, word ptr [bp + 4]
        xchg    bx, word ptr [bp]
        mov     word ptr [bp + 4], bx
        mov     bx, word ptr [bp + 6]
        xchg    bx, word ptr [bp + 2]
        mov     word ptr [bp + 6], bx
line_to_right:
        mov     bx, word ptr [bp + 6]
        sub     bx, word ptr [bp + 2]
        je      line_across
        jns     line_downward
        neg     bx
        neg     si
line_downward:
        push    si
        mov     word ptr [bp - 6], offset line_flat
        cmp     bx, cx
        jle     line_slope
        mov     word ptr [bp - 6], offset line_steep
        xchg    bx, cx
line_slope:
        shl     bx, 1
        mov     word ptr [bp - 2], bx
        sub     bx, cx
        mov     si, bx
        sub     bx, cx
        mov     word ptr [bp - 4], bx
        push    cx
        mov     dx, word ptr [bp + 2]
        mov     cx, word ptr [bp]
        call    address_find
        mov     di, bx
        mov     al, 2
        mov     ah, 1
        shl     ah, cl
        mov     dx, 3c4h
        out     dx, ax
        pop     cx
        inc     cx
        pop     bx
        xchg    ax, word ptr cs:kept
        jmp     word ptr [bp - 6]

; Straight down.
line_down:
        mov     ax, word ptr [bp + 2]
        mov     bx, word ptr [bp + 6]
        mov     cx, bx
        sub     cx, ax
        jge     line_down_start
        neg     cx
        mov     ax, bx
line_down_start:
        inc     cx
        push    cx
        mov     dx, ax
        mov     cx, word ptr [bp]
        call    address_find
        mov     ah, 1
        shl     ah, cl
        mov     al, 2
        mov     dx, 3c4h
        out     dx, ax
        pop     cx
        mov     al, byte ptr [bp + 8]
line_down_point:
        mov     ah, byte ptr es:[bx]
        mov     byte ptr es:[bx], al
        add     bx, si
        loop    line_down_point
        jmp     line_end
        even

; Straight across.
line_across:
        cld
        push    ds
        mov     dx, word ptr [bp + 2]
        mov     cx, word ptr [bp]
        call    address_find
        mov     di, bx
        mov     dh, 0fh
        shl     dh, cl
        mov     cx, word ptr [bp + 4]
        and     cl, 3
        xor     cl, 3
        mov     dl, 0f0h
        sar     dl, cl
        not     dl
        mov     ax, word ptr [bp + 4]
        mov     bx, word ptr [bp]
        mov     cl, 2
        shr     ax, cl
        shr     bx, cl
        mov     cx, ax
        sub     cx, bx
        mov     bx, dx
        mov     al, byte ptr [bp + 8]
        xchg    ax, si
        mov     al, 2
        mov     dx, 3c4h
        or      bh, bh
        js      line_across_middle
        or      cx, cx
        jne     line_across_first
        and     bl, bh
        jmp     short line_across_last
line_across_first:
        mov     ah, bh
        out     dx, ax
        xchg    ax, si
        mov     ah, byte ptr es:[di]
        stosb
        dec     cx
        je      line_across_middle_end
line_across_middle:
        xchg    ax, si
        mov     ah, 0ffh
        out     dx, ax
        xchg    ax, si
line_across_byte:
        mov     ah, byte ptr es:[di]
        stosb
        dec     cx
        jne     line_across_byte
line_across_middle_end:
        xchg    ax, si
line_across_last:
        mov     ah, bl
        out     dx, ax
        xchg    ax, si
        mov     ah, byte ptr es:[di]
        stosb
        pop     ds
        jmp     line_end

; More columns than rows.
line_flat:
        mov     al, byte ptr [bp + 8]
line_flat_point:
        mov     ah, byte ptr es:[di]
        mov     byte ptr es:[di], al
        xchg    ax, word ptr cs:kept
        shl     ah, 1
        and     ah, 0fh
        or      ah, ah
        jne     line_flat_plane
        mov     ah, 1
        inc     di
line_flat_plane:
        out     dx, ax
        xchg    ax, word ptr cs:kept
        or      si, si
        jns     line_flat_row
        add     si, word ptr [bp - 2]
        loop    line_flat_point
        jmp     short line_end
line_flat_row:
        add     si, word ptr [bp - 4]
        add     di, bx
        loop    line_flat_point
        jmp     line_end

; More rows than columns.
line_steep:
        mov     al, byte ptr [bp + 8]
line_steep_point:
        mov     ah, byte ptr es:[di]
        mov     byte ptr es:[di], al
        add     di, bx
        or      si, si
        jns     line_steep_column
        add     si, word ptr [bp - 2]
        loop    line_steep_point
        jmp     short line_end
line_steep_column:
        xchg    ax, word ptr cs:kept
        shl     ah, 1
        and     ah, 0fh
        or      ah, ah
        jne     line_steep_plane
        mov     ah, 1
        inc     di
line_steep_plane:
        out     dx, ax
        xchg    ax, word ptr cs:kept
        add     si, word ptr [bp - 4]
        loop    line_steep_point
line_end:
        mov     dx, 3ceh
        mov     ax, 3
        out     dx, ax
        mov     sp, bp
        pop     cx
        pop     dx
        pop     si
        pop     di
        pop     ax
        pop     bp
        iret

; Never reached.
line_unused:
        pop     bp
        pop     bx
        iret
        even

; 1ah: does nothing.
nothing_1a:
        pop     bx
        iret

; 1dh: moves the picture to the left (CX > 0) or to the right (CX < 0) by CX columns.
columns_scroll:
        pop     bx
        push    ds
        push    si
        push    di
        cmp     cx, 0
        jl      columns_scroll_right
        mov     ax, word ptr cs:page_segment
        mov     ds, ax
        mov     es, ax
        xor     di, di
        mov     si, cx
        shr     si, 1
        shr     si, 1
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        mov     cx, word ptr cs:page_size
        shl     cx, 1
        shl     cx, 1
        shl     cx, 1
        shl     cx, 1
        rep movsb
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        iret
columns_scroll_right:
        neg     cx
        mov     ax, word ptr cs:page_segment
        mov     ds, ax
        mov     es, ax
        mov     ax, word ptr cs:page_size
        shl     ax, 1
        shl     ax, 1
        shl     ax, 1
        shl     ax, 1
        mov     di, ax
        dec     di
        shr     cx, 1
        shr     cx, 1
        mov     si, di
        sub     si, cx
        mov     cx, ax
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        std
        rep movsb
        cld
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        iret
        even

; 1bh: moves CX rows up (DX > 0) or down (DX < 0) by DX rows.
rows_scroll:
        pop     bx
        push    ds
        push    si
        push    di
        cmp     dx, 0
        jl      rows_scroll_down
        mov     ax, cx
        xor     cx, cx
        call    address_find
        mov     cx, es
        mov     ds, cx
        mov     si, bx
        xor     di, di
        mov     bx, word ptr cs:row_bytes
        mul     bx
        mov     cx, ax
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        cld
        rep movsb
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        iret
rows_scroll_down:
        neg     dx
        mov     ax, cx
        xor     cx, cx
        call    address_find
        mov     cx, es
        mov     ds, cx
        mov     si, bx
        mov     dx, word ptr cs:rows
        xor     cx, cx
        call    address_find
        mov     di, bx
        dec     si
        dec     di
        mov     bx, word ptr cs:row_bytes
        mul     bx
        mov     cx, ax
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        std
        rep movsb
        cld
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        iret

; 0ch: chooses the page to draw on.
page_draw_set:
        call    page_choose
        pop     bx
        iret
        even

; 0dh: shows the page AL.
page_show_set:
        cmp     byte ptr cs:mode, 5
        je      page_show_mode_5
        xor     ah, ah
        mov     dx, word ptr cs:page_size
        shr     dx, 1
        shr     dx, 1
        shr     dx, 1
        shr     dx, 1
        mul     dx
        mov     bh, al
        xor     bl, bl
        call    start_send
page_show_end:
        pop     bx
        iret
page_show_mode_5:
        cmp     al, 2
        je      page_show_mode_5_page_2
        cmp     al, 0
        je      page_show_mode_5_page_0
        mov     bx, 0ae80h
        call    start_send
        jmp     page_show_end
page_show_mode_5_page_2:
        mov     bx, 0d720h
        call    start_send
        jmp     page_show_end
page_show_mode_5_page_0:
        mov     bx, 0
        call    start_send
        jmp     page_show_end

; 1ch: copies the page that is drawn on to the page AL.
page_copy:
        push    ds
        push    si
        push    di
        xor     ah, ah
        mov     dx, word ptr cs:page_size
        mul     dx
        add     ax, 0a000h
        mov     es, ax
        mov     ax, word ptr cs:page_segment
        mov     ds, ax
        xor     si, si
        xor     di, di
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        mov     cx, word ptr cs:page_size
        shl     cx, 1
        shl     cx, 1
        shl     cx, 1
        shl     cx, 1
        rep movsb
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        pop     bx
        iret

; 1eh: copies a rectangle from one page to the page that is drawn on. The arguments are those of the C function that calls:
; [bp + 6] = from page, 8 = row, 0ah = column, 0ch = to row, 0eh = to column, 10h = height, 12h = width.
rect_copy:
        pop     bx
        push    ds
        push    si
        push    di
        mov     dx, word ptr [bp + 8]
        mov     cx, word ptr [bp + 0ah]
        call    address_find
        mov     si, bx
        xor     ch, ch
        add     word ptr [bp + 12h], cx
        mov     dx, es
        mov     ds, dx
        mov     ax, word ptr [bp + 6]
        mov     ah, byte ptr cs:page_draw
        call    page_choose
        push    word ptr cs:row_bytes
        mov     dx, word ptr [bp + 0ch]
        mov     cx, word ptr [bp + 0eh]
        call    address_find
        mov     di, bx
        mov     al, ah
        call    page_choose
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        mov     dx, word ptr [bp + 12h]
        add     dx, 3
        shr     dx, 1
        shr     dx, 1
        mov     ax, word ptr [bp + 10h]
        pop     bx
        sub     bx, dx
        push    bp
        mov     bp, word ptr cs:row_bytes
        sub     bp, dx
        cld
rect_copy_row:
        mov     cx, dx
        rep movsb
        add     di, bx
        add     si, bp
        dec     ax
        jne     rect_copy_row
        pop     bp
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        iret

; 0eh: does nothing.
nothing_0e:
        pop     bx
        iret

; 0fh: turns the picture DX of the sprites ES:SI around, left to right. Plane 0 changes with 3 and 1 with 2.
sprite_mirror:
        push    si
        push    di
        push    ds
        mov     ax, word ptr es:[si]
        mul     dx
        add     ax, 7
        mov     di, si
        add     di, ax
        mov     cx, es
        mov     ds, cx
        mov     ah, byte ptr es:[si + 4]
        mov     al, byte ptr es:[si + 5]
        shl     al, 1
        mov     bl, byte ptr es:[si + 6]
        mov     si, di
        test    bl, 80h
        je      mirror_start
        inc     si
mirror_start:
        mov     bx, ax
        mul     ah
        xchg    ax, bx
        push    bx
        push    si
        mov     cx, bx
        shl     bx, 1
        add     bx, cx
        xor     ch, ch
        mov     cl, al
        dec     cx
        add     bx, cx
        mov     cl, ah
        mov     di, si
        add     di, bx
mirror_outer_row:
        mov     ch, al
mirror_outer_byte:
        mov     dh, byte ptr [si]
        xchg    dh, byte ptr [di]
        mov     byte ptr [si], dh
        dec     di
        inc     si
        dec     ch
        jne     mirror_outer_byte
        mov     di, si
        add     di, bx
        dec     cl
        jne     mirror_outer_row
        pop     si
        pop     bx
        add     si, bx
        xor     ch, ch
        mov     cl, al
        dec     cx
        add     bx, cx
        mov     cl, ah
        mov     di, si
        add     di, bx
mirror_inner_row:
        mov     ch, al
mirror_inner_byte:
        mov     dh, byte ptr [si]
        xchg    dh, byte ptr [di]
        mov     byte ptr [si], dh
        dec     di
        inc     si
        dec     ch
        jne     mirror_inner_byte
        mov     di, si
        add     di, bx
        dec     cl
        jne     mirror_inner_row
        pop     ds
        pop     di
        pop     si
        pop     bx
        iret

; 10h: turns the picture DX of the sprites ES:SI upside down.
sprite_flip:
        push    si
        push    di
        push    ds
        mov     ax, word ptr es:[si]
        mul     dx
        add     ax, 7
        mov     di, si
        add     di, ax
        mov     cx, es
        mov     ds, cx
        mov     ah, byte ptr es:[si + 4]
        mov     al, byte ptr es:[si + 5]
        mov     bl, byte ptr es:[si + 6]
        mov     si, di
        mov     cx, 4
        test    bl, 80h
        je      flip_start
        inc     si
flip_start:
        mov     bx, ax
        dec     ah
        mul     ah
        shl     ax, 1
        xchg    ax, bx
flip_plane:
        push    cx
        push    si
        mov     cl, ah
        shr     cl, 1
        mov     di, si
        add     di, bx
flip_row:
        mov     ch, al
        shl     ch, 1
flip_byte:
        mov     dh, byte ptr [si]
        xchg    dh, byte ptr [di]
        mov     byte ptr [si], dh
        inc     di
        inc     si
        dec     ch
        jne     flip_byte
        xor     dh, dh
        mov     dl, al
        shl     dl, 1
        sub     di, dx
        sub     di, dx
        dec     cl
        jne     flip_row
        pop     si
        add     si, bx
        xor     ch, ch
        mov     cl, al
        shl     cl, 1
        add     si, cx
        pop     cx
        loop    flip_plane
        pop     ds
        pop     di
        pop     si
        pop     bx
        iret
        even

; 17h: changes the colors of the picture DX of the sprites ES:SI by the table DS:BX. The see-through color stays.
sprite_recolor:
        pop     bx
        push    di
        mov     ax, word ptr es:[si]
        mov     cx, ax
        mul     dx
        add     ax, 7
        mov     di, si
        add     di, ax
        mov     al, byte ptr es:[si + 6]
        test    al, 80h
        je      recolor_point
        mov     ah, byte ptr es:[di]
        inc     di
recolor_see_through:
        mov     al, byte ptr es:[di]
        cmp     al, ah
        je      recolor_see_through_next
        xlat
        mov     byte ptr es:[di], al
recolor_see_through_next:
        inc     di
        loop    recolor_see_through
        pop     di
        iret
recolor_point:
        mov     al, byte ptr es:[di]
        xlat
        mov     byte ptr es:[di], al
        inc     di
        loop    recolor_point
        pop     di
        iret

; 18h: does nothing.
nothing_18:
        pop     bx
        iret

; 12h: copies 128 rows of 80 bytes of the room to page 1 or 2 (AL). The room lies at a3e8h in rows of 128 bytes; CX = row and DX = column of
; its first point.
view_draw:
        push    ds
        push    si
        push    di
        push    ax
        cmp     al, 1
        je      view_page_1
        mov     ax, 0ad72h
        jmp     short view_copy
view_page_1:
        mov     ax, 0aae8h
view_copy:
        mov     es, ax
        xor     di, di
        mov     ax, 0a3e8h
        mov     ds, ax
        mov     si, cx
        shl     si, 1
        shl     si, 1
        shl     si, 1
        shl     si, 1
        shl     si, 1
        shl     si, 1
        shl     si, 1
        shr     dx, 1
        shr     dx, 1
        add     si, dx
        mov     dx, 3ceh
        mov     ax, 4105h
        out     dx, ax
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        mov     dx, 30h
        mov     al, 80h
        mov     bx, 50h
view_row:
        mov     cx, bx
        rep movsb
        add     si, dx
        dec     al
        jne     view_row
        mov     dx, 3ceh
        mov     ax, 4005h
        out     dx, ax
        pop     ax
        pop     di
        pop     si
        pop     ds
        pop     bx
        iret

; 11h: the row CX at which the screen is split.
split_set:
        call    split_send
        pop     bx
        iret
        even

; 13h: copies BX rows and SI columns from the screen, row DX, column CX, to ES:DI.
rect_get:
        pop     bx
        push    ds
        push    si
        push    di
        push    bx
        push    si
        mov     ax, dx
        mov     bx, cx
        call    address_find
        mov     si, bx
        push    es
        push    ds
        pop     es
        pop     ds
        pop     bx
        xor     ch, ch
        add     bx, cx
        mov     dx, bx
        add     dx, 3
        shr     dx, 1
        shr     dx, 1
        pop     cx
        mov     bx, word ptr cs:row_bytes
        sub     bx, dx
        cld
        mov     ax, 4
get_plane:
        push    cx
        push    si
        push    dx
        mov     dx, 3ceh
        out     dx, ax
        pop     dx
get_row:
        push    cx
        mov     cx, dx
        rep movsb
        add     si, bx
        pop     cx
        loop    get_row
        pop     si
        pop     cx
        inc     ah
        cmp     ah, 4
        jl      get_plane
        pop     di
        pop     si
        pop     ds
        iret

; 14h: copies them back, from ES:DI.
rect_put:
        pop     bx
        push    ds
        push    si
        push    di
        push    bx
        push    si
        mov     ax, dx
        mov     bx, cx
        call    address_find
        mov     si, bx
        xchg    si, di
        pop     bx
        xor     ch, ch
        add     bx, cx
        mov     dx, bx
        add     dx, 3
        shr     dx, 1
        shr     dx, 1
        pop     cx
        mov     bx, word ptr cs:row_bytes
        sub     bx, dx
        cld
        mov     ax, 102h
put_back_plane:
        push    cx
        push    di
        push    dx
        mov     dx, 3c4h
        out     dx, ax
        pop     dx
put_back_row:
        push    cx
        mov     cx, dx
        rep movsb
        add     di, bx
        pop     cx
        loop    put_back_row
        pop     di
        pop     cx
        shl     ah, 1
        cmp     ah, 10h
        jl      put_back_plane
        mov     dx, 3c4h
        mov     ah, 0ffh
        out     dx, ax
        pop     di
        pop     si
        pop     ds
        iret

; 15h: returns DX:AX = address of the settings that the parts of the game share.
settings_get:
        pop     bx
        mov     dx, cs
        mov     ax, offset settings
        iret
        even

; 16h: reads the joystick. Returns AX = buttons, BX and CX = its two directions.
joystick_read:
        pop     bx
        push    si
        push    di
        mov     dx, 201h
        out     dx, al
        mov     cx, 800h
        mov     bl, 3
        jmp     joystick_pause_1
joystick_pause_1:
        jmp     joystick_pause_2
joystick_pause_2:
        cli
        jmp     joystick_watch
joystick_watch:
        in      al, dx
        and     al, bl
        cmp     al, bl
        loope   joystick_watch
        jcxz    joystick_no_answer
        xor     al, bl
        push    ax
        push    cx
        xor     bl, al
        jne     joystick_watch
        jmp     joystick_counts
joystick_no_answer:
        push    bx
        push    cx
joystick_counts:
        sti
        pop     si
        pop     ax
        cmp     al, 3
        je      joystick_together
        pop     di
        pop     ax
        cmp     al, 2
        je      joystick_buttons
        xchg    si, di
        jmp     short joystick_buttons
joystick_together:
        mov     di, si
joystick_buttons:
        mov     dx, 201h
        in      al, dx
        and     ax, 30h
        xor     ax, 30h
        shr     ax, 1
        shr     ax, 1
        shr     ax, 1
        shr     ax, 1
        mov     bx, si
        sub     bx, 800h
        neg     bx
        mov     cx, di
        sub     cx, 800h
        neg     cx
        pop     di
        pop     si
        iret

; The launcher calls this once after loading. 0 = all is well.
driver_start:
        mov     cs:settings, 0
        mov     ax, 0
        retf
        even

; Finds the point in row DX, column CX: ES:BX = address, CX = plane. Keeps AX.
address_find:
        push    si
        push    ax
        mov     ax, dx
        mov     si, cx
        mov     cl, byte ptr cs:row_shift
        shl     ax, cl
        mov     bx, ax
        mov     cl, byte ptr cs:row_shift_2
        shl     ax, cl
        add     bx, ax
        mov     ax, si
        shr     ax, 1
        shr     ax, 1
        add     bx, ax
        mov     cx, si
        and     cx, 3
        mov     ax, word ptr cs:page_segment
        mov     es, ax
        pop     ax
        pop     si
        ret

; Waits until no retrace is running and then until the next one starts.
retrace_wait:
        push    dx
        push    ax
        mov     dx, 3dah
retrace_over:
        in      al, dx
        test    al, 8
        jne     retrace_over
retrace_begins:
        in      al, dx
        test    al, 8
        je      retrace_begins
        pop     ax
        pop     dx
        ret

; Waits until a retrace has begun and is over again.
picture_wait:
        push    dx
        push    ax
        mov     dx, 3dah
picture_retrace_begins:
        in      al, dx
        test    al, 8
        je      picture_retrace_begins
picture_retrace_over:
        in      al, dx
        test    al, 8
        jne     picture_retrace_over
        pop     ax
        pop     dx
        ret

; Tells the card where in its memory the picture starts (BX).
start_send:
        call    picture_wait
        cli
        mov     dx, 3d4h
        mov     ah, bh
        mov     al, 0ch
        out     dx, ax
        mov     ah, bl
        inc     al
        out     dx, ax
        sti
        call    retrace_wait
        ret

; Tells the card the row CX at which it starts again with the memory at 0.
split_send:
        mov     byte ptr cs:split_row, cl
        call    retrace_wait
        mov     dx, 3d4h
        mov     ax, cx
        shl     ax, 1
        mov     bh, ah
        mov     bl, bh
        and     bx, 201h
        mov     cl, 4
        shl     bx, cl
        shl     bh, 1
        mov     ah, al
        mov     al, 18h
        out     dx, ax
        mov     al, 7
        out     dx, al
        inc     dx
        in      al, dx
        dec     dx
        mov     ah, al
        and     ah, 0efh
        or      ah, bl
        mov     al, 7
        out     dx, ax
        mov     al, 9
        out     dx, al
        inc     dx
        in      al, dx
        dec     dx
        mov     ah, al
        and     ah, 0bfh
        or      ah, bh
        mov     al, 9
        out     dx, ax
        ret
        even

; Chooses the page AL for drawing. Mode 5 has other pages: 0 is the one shown, 1 and 2 are smaller, 3 is the room, wider than the screen.
page_choose:
        push    ax
        push    dx
        mov     byte ptr cs:page_draw, al
        xor     ah, ah
        mov     dx, word ptr cs:page_size
        mul     dx
        add     ax, 0a000h
        cmp     byte ptr cs:mode, 5
        jne     page_chosen
        cmp     byte ptr cs:page_draw, 3
        jl      page_narrow
        mov     word ptr cs:row_bytes, 80h
        mov     word ptr cs:page_size, 700h
        mov     cs:row_shift, 6
        mov     cs:row_shift_2, 0
        mov     ax, 0a3e8h
        jmp     short page_chosen
page_narrow:
        mov     word ptr cs:row_bytes, 50h
        mov     word ptr cs:page_size, 0e80h
        mov     cs:row_shift, 4
        mov     cs:row_shift_2, 2
        cmp     byte ptr cs:page_draw, 1
        je      page_narrow_1
        cmp     byte ptr cs:page_draw, 2
        jne     page_chosen
        mov     ax, 0ad72h
        jmp     short page_chosen
page_narrow_1:
        mov     ax, 0aae8h
page_chosen:
        mov     word ptr cs:page_segment, ax
        pop     dx
        pop     ax
        ret

; Clears the memory of the card, unless the mode was asked for with bit 7.
memory_clear:
        cmp     byte ptr cs:memory_keep, 0
        jne     memory_clear_end
        push    di
        mov     dx, 3c4h
        mov     ax, 0f02h
        out     dx, ax
        mov     ax, 0a000h
        mov     es, ax
        sub     di, di
        mov     ax, di
        mov     cx, 8000h
        cld
        rep stosw
        pop     di
memory_clear_end:
        ret

color_mode   db 0
unused_byte  db 0fh
mode         db 0
page_draw    db 0
memory_keep  db 0
row_shift    db 0               ; address = (row << row_shift) + (row << row_shift_2) + column / 4
row_shift_2  db 0
row_bytes    dw 50h
rows         dw 0c8h
page_size    dw 400h            ; in units of 16 bytes
kept         dw 0
page_segment dw 0a000h
split_row    db 0
skip_left    dw 0               ; these are used by sprite_put_cut
skip_right   dw 0
cut_rows     dw 0
skip_row     dw 0
gap          dw 0
cut_bytes    dw 0
part         db 0
has_gap      db 0
planes_skip  db 0
planes_left  db 0

; Registers and values for the 480 lines of 320 x 240.
timing       dw 0d06h, 3e07h, 4109h, 0ea10h, 0ac11h, 0df12h, 0014h, 0e715h, 0616h, 0e317h
timing_count equ ($ - timing) / 2

; Not used by the driver itself: CODE.1 and CODE.2 keep here what they have to tell each other (config_t in engine.h).
settings     db 80h dup (0)
CODE    ends
        end
