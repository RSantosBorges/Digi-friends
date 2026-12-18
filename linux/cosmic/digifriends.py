#!/usr/bin/env python3
"""GTK and layer-shell adapter for the DigiFriends Rust engine."""
import ctypes as c
from functools import lru_cache
import fcntl
import os
from pathlib import Path
import pwd
import signal
import sys
import tempfile
import time

import cairo
import gi

gi.require_foreign("cairo")
for namespace, version in (
    ("Gtk", "3.0"), ("Gdk", "3.0"), ("PangoCairo", "1.0"),
):
    gi.require_version(namespace, version)
from gi.repository import Gdk, GLib, GLibUnix, Gtk, Pango, PangoCairo

# The generic GTK frontend imports the renderer and engine bridge from here.
# It does not need these compositor-specific pieces, even on Wayland.
try:
    gi.require_version("GtkLayerShell", "0.1")
    from gi.repository import GtkLayerShell
except (ImportError, ValueError):
    GtkLayerShell = None
try:
    gi.require_version("AppIndicator3", "0.1")
    from gi.repository import AppIndicator3
except (ImportError, ValueError):
    AppIndicator3 = None

BASE = Path(__file__).resolve().parent
NAMES = ("Lopmon", "Veemon", "Growlmon")
LANGUAGE_NAMES = {"pt": "Português", "en": "English", "es": "Español"}
LANGUAGE_IDS = {"pt": 0, "en": 1, "es": 2}
MENU_TEXT = {
    "pt": {
        "language": "Idioma", "pause": "Pausar", "resume": "Voltar a passear",
        "hide": "Esconder todos", "show": "Mostrar todos",
        "invite": "Convidar pra conversar", "quit": "Sair", "friend": "amigo",
    },
    "en": {
        "language": "Language", "pause": "Pause", "resume": "Keep wandering",
        "hide": "Hide everyone", "show": "Show everyone",
        "invite": "Invite friends to chat", "quit": "Quit", "friend": "friend",
    },
    "es": {
        "language": "Idioma", "pause": "Pausar", "resume": "Seguir paseando",
        "hide": "Ocultar a todos", "show": "Mostrar a todos",
        "invite": "Invitar a charlar", "quit": "Salir", "friend": "amigo",
    },
}
COLORS = ((.92, .65, .76), (.51, .79, 1), (1, .57, .50))
GROUPS = ((0, 1), (0, 2), (1, 2), (0, 1, 2))
LOPMON = tuple(f"small-{i}.png" for i in range(15)) + tuple(f"portrait-{i}.png" for i in range(5))
FRAMES = (tuple(f"{pose}-{i}.png" for pose in ("front", "back") for i in range(6))
          + ("crouch.png", "hop.png", "sit.png", "portrait-0.png", "portrait-1.png",
             "portrait-2.png", "portrait-hop.png", "damage.png"))
ASSETS = (LOPMON,) + tuple(tuple(f"{name.lower()}/{file}" for file in FRAMES) for name in NAMES[1:])


class Rect(c.Structure):
    _fields_ = [(name, c.c_int) for name in ("x", "y", "width", "height")]

    def tuple(self):
        return self.x, self.y, self.width, self.height


class Pet(c.Structure):
    _fields_ = [(name, c.c_double) for name in ("x", "y", "scale", "lift")] + [
        ("frame", c.c_int), ("visible", c.c_int)
    ]


class Bubble(c.Structure):
    _fields_ = [("serial", c.c_uint64), ("who", c.c_size_t),
                ("text", c.c_char_p), ("first", c.c_char_p), ("second", c.c_char_p)]


class Snapshot(c.Structure):
    _fields_ = [("pets", Pet * 3), ("bubbles", Bubble * 4), ("count", c.c_size_t)]


def load_engine():
    core = c.CDLL(str(BASE / "libdigi_friends_core.so"))
    signatures = {
        "new": (c.c_void_p, c.c_uint64), "free": (None, c.c_void_p),
        "resize": (c.c_bool, c.c_void_p, c.c_int, c.c_int),
        "tick": (c.c_bool, c.c_void_p, c.c_double),
        "pause": (c.c_bool, c.c_void_p), "hide": (c.c_bool, c.c_void_p),
        "language": (c.c_bool, c.c_void_p, c.c_int),
        "pet": (None, c.c_void_p, c.c_size_t, c.c_bool),
        "invite": (c.c_bool, c.c_void_p, c.c_size_t),
        "view": (None, c.c_void_p, c.POINTER(Snapshot)),
        "hit": (None, c.c_void_p, c.c_size_t, Rect),
        "answer": (c.c_bool, c.c_void_p, c.c_size_t, c.c_uint64, c.c_size_t),
        "press": (c.c_bool, c.c_void_p, c.c_double, c.c_double),
        "motion": (c.c_bool, c.c_void_p, c.c_double, c.c_double),
        "release": (c.c_bool, c.c_void_p),
        "activity": (c.c_int, c.c_void_p),
        "card": (None, c.c_int, c.c_int, c.c_int, c.c_int, Rect, c.POINTER(Rect), c.c_size_t, c.POINTER(Rect)),
    }
    for name, (result, *arguments) in signatures.items():
        function = getattr(core, f"digi_layer_{name}")
        function.restype = result
        function.argtypes = arguments
        setattr(core, name, function)
    return core


def language_path():
    configured = os.environ.get("XDG_CONFIG_HOME")
    config = Path(configured) if configured else Path.home() / ".config"
    if not config.is_absolute():
        config = Path.home() / ".config"
    return config / "digi-friends" / "cosmic-language"


def load_language(path):
    try:
        value = path.read_text(encoding="ascii").strip()
    except (OSError, UnicodeError):
        return "pt"
    return value if value in LANGUAGE_IDS else "pt"


def save_language(path, language):
    path.parent.mkdir(parents=True, exist_ok=True)
    pending = None
    try:
        with tempfile.NamedTemporaryFile(
            dir=path.parent, prefix=".cosmic-language-", mode="w", encoding="ascii", delete=False,
        ) as stream:
            pending = Path(stream.name)
            stream.write(language + "\n")
        pending.replace(path)
    finally:
        if pending is not None:
            pending.unlink(missing_ok=True)


def account_name():
    try:
        account = pwd.getpwuid(os.getuid())
    except KeyError:
        return os.environ.get("USER")
    name = account.pw_gecos.split(",")[0].strip()
    return name.split()[0] if name else account.pw_name


def rounded(cr, x, y, w, h, radius):
    cr.new_sub_path()
    for cx, cy, angle in ((x+w-radius,y+radius,-90),(x+w-radius,y+h-radius,0),
                          (x+radius,y+h-radius,90),(x+radius,y+radius,180)):
        cr.arc(cx, cy, radius, angle * .017453292519943295, (angle+90) * .017453292519943295)
    cr.close_path()


def hit(box, x, y):
    bx, by, w, h = box
    return bx <= x < bx+w and by <= y < by+h


class Desktop:
    def __init__(self, testing=False, config_path=None):
        self.core = load_engine()
        # The smoke test uses a seed with an offer on the first click for all three.
        seed = 15 if testing else time.monotonic_ns() ^ os.getpid()
        self.state = self.core.new(seed)
        self.language_path = config_path if config_path is not None else language_path()
        self.language = load_language(self.language_path)
        self.core.language(self.state, LANGUAGE_IDS[self.language])
        self.snapshot = Snapshot()
        self.name = account_name()
        self.paused = self.hidden = False
        self.width = self.height = 0
        self.region = ()
        self.damage = ()
        self.buttons = []
        self.plan = None

        self.window = Gtk.Window(type=Gtk.WindowType.TOPLEVEL)
        self.window.set_title("DigiFriends")
        self.window.set_decorated(False)
        self.window.set_app_paintable(True)
        self.window.set_visual(self.window.get_screen().get_rgba_visual())
        GtkLayerShell.init_for_window(self.window)
        GtkLayerShell.set_namespace(self.window, "digifriends")
        GtkLayerShell.set_layer(self.window, GtkLayerShell.Layer.BOTTOM)
        GtkLayerShell.set_keyboard_mode(self.window, GtkLayerShell.KeyboardMode.NONE)
        for edge in (GtkLayerShell.Edge.LEFT, GtkLayerShell.Edge.RIGHT,
                     GtkLayerShell.Edge.TOP, GtkLayerShell.Edge.BOTTOM):
            GtkLayerShell.set_anchor(self.window, edge, True)
        self.window.set_default_size(1, 1)
        self.window.add_events(Gdk.EventMask.BUTTON_PRESS_MASK | Gdk.EventMask.BUTTON_RELEASE_MASK |
                               Gdk.EventMask.POINTER_MOTION_MASK)
        for event, callback in (("draw", self.draw), ("size-allocate", self.resize),
                                ("button-press-event", self.press), ("motion-notify-event", self.motion),
                                ("button-release-event", self.release)):
            self.window.connect(event, callback)
        self.window.connect("destroy", lambda *_: Gtk.main_quit())
        self.window.connect("realize", lambda w: w.get_window().input_shape_combine_region(cairo.Region(), 0, 0))
        self.menu = Gtk.Menu()
        self.controls()
        self.indicator = AppIndicator3.Indicator.new("digifriends", str(BASE / "digifriends.png"),
                                                      AppIndicator3.IndicatorCategory.APPLICATION_STATUS)
        self.indicator.set_title("DigiFriends")
        self.indicator.set_menu(self.menu)
        self.indicator.set_status(AppIndicator3.IndicatorStatus.ACTIVE)
        self.window.show_all()
        if not testing:
            self.window.add_tick_callback(self.tick)

    def controls(self):
        def item(parent, name, callback):
            row = Gtk.MenuItem.new_with_label(name)
            row.connect("activate", lambda *_: callback())
            parent.append(row)
            return row

        self.pause_item = item(self.menu, "", self.pause)
        self.hide_item = item(self.menu, "", self.hide)
        self.invite_item = Gtk.MenuItem.new()
        groups = Gtk.Menu()
        self.invite_rows = []
        for index, members in enumerate(GROUPS):
            label = " + ".join(NAMES[i] for i in members)
            self.invite_rows.append(item(groups, label, lambda index=index: self.invite(index)))
        self.invite_item.set_submenu(groups)
        self.menu.append(self.invite_item)
        self.menu.append(Gtk.SeparatorMenuItem())
        self.pet_flags = []
        for i, name in enumerate(NAMES):
            flag = Gtk.CheckMenuItem.new_with_label(name)
            flag.set_active(True)
            flag.connect("toggled", lambda m, i=i: self.toggle_pet(i, m.get_active()))
            self.menu.append(flag)
            self.pet_flags.append(flag)

        self.menu.append(Gtk.SeparatorMenuItem())
        self.language_item = Gtk.MenuItem.new()
        languages = Gtk.Menu()
        self.language_rows = {}
        group = None
        for code, name in LANGUAGE_NAMES.items():
            row = Gtk.RadioMenuItem.new_with_label_from_widget(group, name)
            languages.append(row)
            self.language_rows[code] = row
            group = row
        self.language_rows[self.language].set_active(True)
        for code, row in self.language_rows.items():
            row.connect("toggled", self.select_language, code)
        self.language_item.set_submenu(languages)
        self.menu.append(self.language_item)

        self.menu.append(Gtk.SeparatorMenuItem())
        self.quit_item = item(self.menu, "", Gtk.main_quit)
        self.refresh_menu()
        self.menu.show_all()

    def refresh_menu(self):
        text = MENU_TEXT[self.language]
        self.pause_item.set_label(text["resume"] if self.paused else text["pause"])
        self.hide_item.set_label(text["show"] if self.hidden else text["hide"])
        self.invite_item.set_label(text["invite"])
        self.language_item.set_label(text["language"])
        self.quit_item.set_label(text["quit"])
        self.refresh_invites()

    def refresh_invites(self):
        # A hidden participant cannot join; reflect the Rust predicate in the UI.
        any_available = False
        for row, members in zip(self.invite_rows, GROUPS, strict=True):
            available = all(self.pet_flags[i].get_active() for i in members)
            row.set_sensitive(available)
            any_available |= available
        self.invite_item.set_sensitive(any_available)

    def select_language(self, item, code):
        if not item.get_active() or self.language == code:
            return
        if not self.core.language(self.state, LANGUAGE_IDS[code]):
            return
        self.language = code
        self.buttons.clear()
        self.refresh_menu()
        self.invalidate()
        try:
            save_language(self.language_path, code)
        except OSError as error:
            print(f"DigiFriends: {self.language_path}: {error}", file=sys.stderr)

    def pause(self):
        self.paused = self.core.pause(self.state)
        self.refresh_menu()
        self.invalidate()

    def hide(self):
        self.hidden = self.core.hide(self.state)
        self.refresh_menu()
        if self.hidden:
            self.window.hide()
        else:
            self.window.show_all()
            self.invalidate()

    def toggle_pet(self, i, visible):
        self.core.pet(self.state, i, visible)
        self.refresh_invites()
        self.invalidate()

    def invite(self, i):
        if not all(self.pet_flags[pet].get_active() for pet in GROUPS[i]):
            return False
        if self.hidden:
            self.hide()
        if self.paused:
            self.pause()
        return self.core.invite(self.state, i)

    def resize(self, _, allocation):
        if allocation.width < 260 or allocation.height < 240:
            return
        self.width, self.height = allocation.width, allocation.height
        if self.core.resize(self.state, self.width, self.height):
            print(f"Camada Wayland pronta: {self.width}x{self.height}; 3 sprites", flush=True)
        self.invalidate()

    def tick(self, _, clock):
        if self.core.tick(self.state, clock.get_frame_time() / 1e6):
            self.invalidate()
        return True

    @lru_cache(maxsize=60)
    def asset(self, i, frame):
        return cairo.ImageSurface.create_from_png(str(BASE / "sprites" / ASSETS[i][frame]))

    @lru_cache(maxsize=192)
    def layout(self, text, width, size=11, bold=False):
        layout = self.window.create_pango_layout(text)
        layout.set_font_description(Pango.FontDescription(f"Sans {'Bold ' if bold else ''}{size}"))
        layout.set_width(width * Pango.SCALE)
        layout.set_wrap(Pango.WrapMode.WORD_CHAR)
        return layout

    @staticmethod
    def text(cr, layout, x, y, color):
        cr.set_source_rgb(*color)
        cr.move_to(x, y)
        PangoCairo.show_layout(cr, layout)

    def render_plan(self):
        self.core.view(self.state, c.byref(self.snapshot))
        poses = {}
        for i, pet in enumerate(self.snapshot.pets):
            if not pet.visible or not self.width:
                continue
            sprite = self.asset(i, pet.frame)
            sw = round(sprite.get_width() * pet.scale)
            sh = round(sprite.get_height() * pet.scale)
            x = int(max(4, min(self.width-sw-4, pet.x-sw/2)))
            y = int(max(4, min(self.height-sh-4, pet.y-sh-pet.lift)))
            poses[i] = (sprite, pet.scale, Rect(x,y,sw,sh))
        cards = []
        if self.snapshot.count and self.width >= 260:
            width = min(298, max(185, (self.width-24) // min(2, self.snapshot.count)))
            occupied = (Rect * 6)(*(pose[2] for pose in poses.values()))
            count = len(poses)
            for bubble in self.snapshot.bubbles[:self.snapshot.count]:
                name = self.name or MENU_TEXT[self.language]["friend"]
                body = bubble.text.decode().replace("{usuario}", name)
                text = self.layout(body, width-26)
                _, height = text.get_pixel_size()
                caption = Rect()
                self.core.card(self.width,self.height,width,46+height+(32 if bubble.first else 0),
                               poses[bubble.who][2],occupied,count,c.byref(caption))
                x,y,w,h = caption.tuple()
                occupied[count] = Rect(x-3,y-3,w+9,h+10)
                count += 1
                cards.append((bubble.serial,bubble.who,bubble.first,bubble.second,text,caption))
        return sorted(poses.items(), key=lambda pose: self.snapshot.pets[pose[0]].y), cards

    def invalidate(self):
        if not self.width:
            return
        self.plan = self.render_plan()
        poses,cards = self.plan
        damage = tuple((r.x-4,r.y-4,r.width+8,r.height+8) for _,(_,_,r) in poses)
        damage += tuple((r.x-3,r.y-3,r.width+9,r.height+10) for _,_,_,_,_,r in cards)
        for x,y,w,h in self.damage + damage:
            self.window.queue_draw_area(x,y,w,h)
        self.damage = damage

    def draw(self, window, cr):
        cr.save()
        cr.set_operator(cairo.OPERATOR_SOURCE)
        cr.set_source_rgba(0,0,0,0)
        cr.paint()
        cr.restore()
        poses,cards = self.plan if self.plan is not None else self.render_plan()
        rects = []
        self.buttons = []
        for i,(sprite,scale,rect) in poses:
            x,y,sw,sh = rect.tuple()
            cr.save()
            cr.translate(x,y)
            cr.scale(scale,scale)
            cr.set_source_surface(sprite,0,0)
            cr.get_source().set_filter(cairo.FILTER_NEAREST)
            cr.paint()
            cr.restore()
            box = (x+3,y+3,sw-6,sh-4)
            self.core.hit(self.state,i,Rect(*box))
            rects.append(box)
        for serial,who,first,second,text,rect in cards:
            x,y,ww,height = rect.tuple()
            color = COLORS[who]
            rounded(cr,x+2,y+3,ww,height,13)
            cr.set_source_rgba(0,0,0,.34)
            cr.fill()
            rounded(cr,x,y,ww,height,13)
            cr.set_source_rgba(.065,.085,.14,.97)
            cr.fill_preserve()
            cr.set_source_rgba(*color,.73)
            cr.set_line_width(1)
            cr.stroke()
            self.text(cr,self.layout(NAMES[who],ww-26,10,True),x+13,y+9,color)
            self.text(cr,text,x+13,y+31,(.95,.96,1))
            if first:
                bw = (ww-32)//2
                for i,label in enumerate((first,second)):
                    bx,by = x+12+i*(bw+8),y+height-33
                    box = (bx,by,bw,25)
                    self.buttons.append((box,who,serial,i))
                    rects.append(box)
                    rounded(cr,*box,7)
                    cr.set_source_rgba(*color,.23)
                    cr.fill()
                    self.text(cr,self.layout(label.decode(),bw-12,9,True),bx+6,by+4,(.99,.99,1))
        if getattr(self, "shape_input", True) and self.region != tuple(rects):
            region = cairo.Region()
            for box in rects:
                region.union(cairo.RectangleInt(*box))
            window.get_window().input_shape_combine_region(region,0,0)
            self.region = tuple(rects)
        return True

    def press(self, _, event):
        if event.button != 1 or self.paused:
            return False
        for box,who,serial,choice in reversed(self.buttons):
            if hit(box,event.x,event.y) and self.core.answer(self.state,who,serial,choice):
                self.invalidate()
                return True
        return self.core.press(self.state,event.x,event.y)

    def motion(self, _, event):
        return self.core.motion(self.state,event.x,event.y)

    def release(self, _, event):
        return event.button == 1 and self.core.release(self.state)


def smoke(app):
    from types import SimpleNamespace
    import traceback

    def check():
        try:
            assert app.width >= 260 and app.window.get_mapped()
            now = 0.
            surface = cairo.ImageSurface(cairo.FORMAT_ARGB32,app.width,app.height)
            assert len(app.render_plan()[0]) == 3
            for who in range(3):
                app.invalidate()
                app.draw(app.window,cairo.Context(surface))
                pose = dict(app.plan[0])[who][2]
                event = SimpleNamespace(button=1,x=pose.x+pose.width/2,y=pose.y+pose.height/2)
                assert app.press(None,event) and app.release(None,event)
            for _ in range(17):
                now += .04
                app.core.tick(app.state,now)
            app.invalidate()
            app.draw(app.window,cairo.Context(surface))
            assert len(app.buttons) == 6
            others = {who:serial for _,who,serial,_ in app.buttons if who != 2}
            box,_,_,_ = next(button for button in app.buttons if button[1] == 2 and button[3] == 1)
            assert app.press(None,SimpleNamespace(button=1,x=box[0]+3,y=box[1]+3))
            app.core.view(app.state,c.byref(app.snapshot))
            assert {bubble.who:bubble.serial for bubble in app.snapshot.bubbles[:app.snapshot.count]
                    if bubble.who != 2} == others
            for group,members in enumerate(GROUPS):
                assert app.invite(group)
                speakers = set()
                for _ in range(2600):
                    now += .04
                    app.core.tick(app.state,now)
                    app.core.view(app.state,c.byref(app.snapshot))
                    speakers.update(b.who for b in app.snapshot.bubbles[:app.snapshot.count] if b.who in members)
                    if app.core.activity(app.state) == 0:
                        break
                assert speakers == set(members) and app.core.activity(app.state) == 0
            assert app.language == "pt" and not app.language_path.exists()
            for language in ("en", "es", "pt"):
                app.language_rows[language].activate()
                assert app.language == language
                assert load_language(app.language_path) == language
                assert app.language_item.get_label() == MENU_TEXT[language]["language"]
                assert app.quit_item.get_label() == MENU_TEXT[language]["quit"]
                app.pause_item.activate()
                assert app.pause_item.get_label() == MENU_TEXT[language]["resume"]
                app.pause_item.activate()
                assert app.pause_item.get_label() == MENU_TEXT[language]["pause"]
                assert [key for key, row in app.language_rows.items() if row.get_active()] == [language]
            print("COSMIC language: PT default and PT/EN/ES tray selection and persistence OK", flush=True)
            print("Smoke Wayland OK: cliques, três balões, resposta independente, três duplas e trio",flush=True)
        except BaseException:
            traceback.print_exc()
            app.smoke_status = 3
        Gtk.main_quit()
        return False

    GLib.timeout_add(1700,check)


def main():
    if GtkLayerShell is None or AppIndicator3 is None or not GtkLayerShell.is_supported():
        print("Modo desktop indisponível: faltam layer-shell ou StatusNotifier; usando GTK.", file=sys.stderr)
        # Signal only an unsupported backend, not a generic failure after startup.
        return 78
    testing = "--smoke" in sys.argv
    lock_name = "digifriends-smoke.lock" if testing else "digifriends-gtk.lock"
    fd = os.open(Path(os.environ["XDG_RUNTIME_DIR"])/lock_name,os.O_CREAT | os.O_RDWR | os.O_NOFOLLOW,0o600)
    try:
        try:
            fcntl.flock(fd,fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            return 0

        def run(config_path=None):
            app = Desktop(testing, config_path)
            if testing:
                app.smoke_status = 0
                smoke(app)
            GLibUnix.signal_add(GLib.PRIORITY_DEFAULT,signal.SIGTERM,lambda: Gtk.main_quit() or False)
            Gtk.main()
            app.core.free(app.state)
            return app.smoke_status if testing else 0

        if testing:
            with tempfile.TemporaryDirectory(prefix="digifriends-language-") as directory:
                return run(Path(directory) / "cosmic-language")
        return run()
    finally:
        os.close(fd)


if __name__ == "__main__":
    raise SystemExit(main())
