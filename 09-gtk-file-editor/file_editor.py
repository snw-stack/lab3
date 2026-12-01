from pathlib import Path

import gi

gi.require_version("Gtk", "4.0")
from gi.repository import GLib, Gtk


class EditorWindow(Gtk.ApplicationWindow):
    def __init__(self, application):
        super().__init__(application=application, title="lab3 editor")
        self.set_default_size(700, 500)
        self.path = None

        layout = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        layout.set_margin_top(12)
        layout.set_margin_bottom(12)
        layout.set_margin_start(12)
        layout.set_margin_end(12)

        toolbar = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        for label, handler in (
            ("Open", self.open_document),
            ("Save", self.save_document),
            ("Save As", self.save_as_document),
        ):
            button = Gtk.Button(label=label)
            button.connect("clicked", handler)
            toolbar.append(button)

        view = Gtk.TextView()
        view.set_monospace(True)
        view.set_wrap_mode(Gtk.WrapMode.WORD_CHAR)
        self.buffer = view.get_buffer()
        self.buffer.connect("modified-changed", self.update_title)

        scroller = Gtk.ScrolledWindow()
        scroller.set_hexpand(True)
        scroller.set_vexpand(True)
        scroller.set_child(view)

        self.status = Gtk.Label(label="New document")
        self.status.set_xalign(0)
        layout.append(toolbar)
        layout.append(scroller)
        layout.append(self.status)
        self.set_child(layout)

    def update_title(self, _buffer):
        name = self.path.name if self.path else "Untitled"
        marker = "*" if self.buffer.get_modified() else ""
        self.set_title(f"{marker}{name} - lab3 editor")

    def open_document(self, _button):
        if self.buffer.get_modified():
            self.status.set_text("Save your changes before opening another file.")
            return
        dialog = Gtk.FileDialog()
        dialog.set_title("Open text file")
        dialog.open(self, None, self.finish_open)

    def finish_open(self, dialog, result):
        try:
            selected = dialog.open_finish(result)
        except GLib.Error:
            return
        path = selected.get_path()
        if path is None:
            self.status.set_text("Choose a local file.")
            return
        self.load_file(Path(path))

    def load_file(self, path):
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as error:
            self.status.set_text(f"Open failed: {error}")
            return
        self.buffer.set_text(text)
        self.buffer.set_modified(False)
        self.path = path
        self.update_title(self.buffer)
        self.status.set_text(f"Opened {path}")

    def save_document(self, _button):
        if self.path is None:
            self.save_as_document(_button)
        else:
            self.write_file(self.path)

    def save_as_document(self, _button):
        dialog = Gtk.FileDialog()
        dialog.set_title("Save text file")
        dialog.set_initial_name(self.path.name if self.path else "notes.txt")
        dialog.save(self, None, self.finish_save_as)

    def finish_save_as(self, dialog, result):
        try:
            selected = dialog.save_finish(result)
        except GLib.Error:
            return
        path = selected.get_path()
        if path is None:
            self.status.set_text("Choose a local file.")
            return
        self.write_file(Path(path))

    def write_file(self, path):
        start, end = self.buffer.get_bounds()
        text = self.buffer.get_text(start, end, False)
        try:
            path.write_text(text, encoding="utf-8")
        except OSError as error:
            self.status.set_text(f"Save failed: {error}")
            return
        self.path = path
        self.buffer.set_modified(False)
        self.update_title(self.buffer)
        self.status.set_text(f"Saved {path}")


def activate(application):
    window = EditorWindow(application)
    window.present()


if __name__ == "__main__":
    app = Gtk.Application(application_id="org.example.lab3.editor")
    app.connect("activate", activate)
    raise SystemExit(app.run(None))
