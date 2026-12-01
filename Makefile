NAME = dosexec

!ifdef __MAKEFILES__
# --- Open Watcom ---
CC       = wcc
RC       = wrc
LINK     = wlink
CFLAGS   = -zWs -os -bt=windows -fo=.obj
RESBIND  = -30
RCFLAGS  = -30 -ad -r -bt=windows
SEGMENTS = seg TYPE CODE PR MOV DIS, TYPE DATA PR MOV
LDFLAGS  = name $(NAME) sys windows op st=4096 FIL $(NAME).obj $(SEGMENTS)
CLEAN    = .SYMBOLIC
!else
# --- Microsoft Visual C++ ---
CC       = cl
RC       = rc
LINK     = link
CFLAGS   = /W3 /GA /GEs /GEm /Gf /Os /D "WINVER"="0x0300" /c
RESBIND  = /30
RCFLAGS  = /r
LIBS     = oldnames libw slibcew
LDFLAGS  = /NOD /PACKC:61440 /STACK:4096 /ALIGN:16 /ONERROR:NOEXE $(NAME).obj, $(NAME).exe, nul, $(LIBS), $(NAME).def;
CLEAN    =
!endif

!ifdef __UNIX__
RM       = rm -f
NULL     = /dev/null
!else
RM       = del
NULL     = nul
!endif

all: $(NAME).exe

$(NAME).obj: $(NAME).c
	$(CC) $(CFLAGS) $(NAME).c

$(NAME).res: $(NAME).rc
	$(RC) $(RCFLAGS) $(NAME).rc

$(NAME).exe: $(NAME).obj $(NAME).res
	$(LINK) $(LDFLAGS)
	$(RC) $(RESBIND) $(NAME).res $(NAME).exe

clean: $(CLEAN)
	@$(RM) *.obj 2>$(NULL)
	@$(RM) *.res 2>$(NULL)
	@$(RM) *.exe 2>$(NULL)
	@$(RM) *.err 2>$(NULL)
