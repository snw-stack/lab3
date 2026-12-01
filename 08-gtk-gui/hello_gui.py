import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gtk


class GreetingWindow(Gtk.ApplicationWindow):
    def __init__(self, application):
        super().__init__(application=application, title="lab3 GUI")
        self.set_default_size(320, 180)

        layout = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=12)
        layout.set_margin_top(20)
        layout.set_margin_bottom(20)
        layout.set_margin_start(20)
        layout.set_margin_end(20)

        self.entry = Gtk.Entry()
        self.entry.set_placeholder_text("Enter your name")
        self.entry.connect("activate", self.say_hello)

        button = Gtk.Button(label="Say hello")
        button.connect("clicked", self.say_hello)

        self.result = Gtk.Label(label="Enter a name and click the button.")
        layout.append(self.entry)
        layout.append(button)
        layout.append(self.result)
        self.set_child(layout)

    def say_hello(self, _widget):
        name = self.entry.get_text().strip() or "Linux"
        self.result.set_text(f"Hello, {name}!")


def activate(application):
    window = GreetingWindow(application)
    window.present()


app = Gtk.Application(application_id="org.example.lab3.greeting")
app.connect("activate", activate)
raise SystemExit(app.run(None))
