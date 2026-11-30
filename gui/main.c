#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fatlink/fatlink.h"
#include "fatlink/entropy.h"

#define GUI_MAX_MULT 100000

static GtkWidget *window;
static GtkWidget *url_entry;
static GtkWidget *mult_entry;
static GtkWidget *result_view;
static GtkWidget *status;

static void set_status(const char *msg)
{
    gtk_label_set_text(GTK_LABEL(status), msg);
}

static void set_result(const char *text, size_t len)
{
    GtkTextBuffer *b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(result_view));
    gtk_text_buffer_set_text(b, text, (gint)len);
}

static char *get_result(void)
{
    GtkTextBuffer *b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(result_view));
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(b, &start, &end);
    return gtk_text_buffer_get_text(b, &start, &end, FALSE);
}

static char *choose_file(const char *title, GtkFileChooserAction action,
                         const char *accept_label)
{
    char *path = NULL;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(title, GTK_WINDOW(window),
                                                    action, "Cancel",
                                                    GTK_RESPONSE_CANCEL,
                                                    accept_label,
                                                    GTK_RESPONSE_ACCEPT, NULL);
    if (action == GTK_FILE_CHOOSER_ACTION_SAVE) {
        gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog),
                                                       TRUE);
        gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog),
                                          "fatlink.txt");
    }
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
        path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);
    return path;
}

static void show_decoded(char *url)
{
    if (!g_utf8_validate(url, -1, NULL)) {
        set_status("decoded, but the result is not valid text");
    } else {
        set_result(url, strlen(url));
        set_status("got the original link back");
    }
    free(url);
}

static void on_make(GtkWidget *w G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED)
{
    const char *url = gtk_entry_get_text(GTK_ENTRY(url_entry));
    const char *mtext = gtk_entry_get_text(GTK_ENTRY(mult_entry));
    uint64_t mult;
    fl_opts o;
    fl_status st;
    char *buf = NULL;
    size_t size = 0;
    FILE *mem;
    char msg[128];

    if (strlen(url) == 0) {
        set_status("type a link first");
        return;
    }

    st = fl_parse_mult(mtext, &mult);
    if (st != FL_OK) {
        set_status("bad number in the times box");
        return;
    }
    if (mult > GUI_MAX_MULT) {
        snprintf(msg, sizeof msg,
                 "too big for the gui, max is %d (use the cli)", GUI_MAX_MULT);
        set_status(msg);
        return;
    }

    o.base = FL_DEFAULT_BASE;
    o.mult = mult;
    o.seed = fl_seed_from_system();

    mem = open_memstream(&buf, &size);
    if (!mem) {
        set_status("could not allocate memory");
        return;
    }
    st = fl_encode(url, &o, mem);
    fclose(mem);

    if (st != FL_OK) {
        set_status(fl_strerror(st));
        free(buf);
        return;
    }

    set_result(buf, size);
    snprintf(msg, sizeof msg, "done, %zu characters", size);
    set_status(msg);
    free(buf);
}

static void on_decode(GtkWidget *w G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED)
{
    char *text = get_result();
    char *url = NULL;
    FILE *in;
    fl_status st;

    if (strlen(text) == 0) {
        set_status("paste a fat link in the big box first");
        g_free(text);
        return;
    }

    in = fmemopen(text, strlen(text), "r");
    if (!in) {
        set_status("could not read the box");
        g_free(text);
        return;
    }
    st = fl_decode(in, &url);
    fclose(in);
    g_free(text);

    if (st != FL_OK) {
        set_status(fl_strerror(st));
        return;
    }
    show_decoded(url);
}

static void on_decode_file(GtkWidget *w G_GNUC_UNUSED,
                           gpointer data G_GNUC_UNUSED)
{
    char *path = choose_file("decode from file", GTK_FILE_CHOOSER_ACTION_OPEN,
                             "Open");
    char *url = NULL;
    FILE *in;
    fl_status st;

    if (!path)
        return;
    in = fopen(path, "rb");
    if (!in) {
        set_status("could not open that file");
        g_free(path);
        return;
    }
    st = fl_decode(in, &url);
    fclose(in);
    g_free(path);

    if (st != FL_OK) {
        set_status(fl_strerror(st));
        return;
    }
    show_decoded(url);
}

static void on_copy(GtkWidget *w G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED)
{
    char *text = get_result();
    gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), text, -1);
    g_free(text);
    set_status("copied to clipboard");
}

static void on_save(GtkWidget *w G_GNUC_UNUSED, gpointer data G_GNUC_UNUSED)
{
    char *text = get_result();
    char *path;
    GError *err = NULL;

    if (strlen(text) == 0) {
        set_status("nothing to save");
        g_free(text);
        return;
    }
    path = choose_file("save to file", GTK_FILE_CHOOSER_ACTION_SAVE, "Save");
    if (!path) {
        g_free(text);
        return;
    }
    if (g_file_set_contents(path, text, -1, &err)) {
        set_status("saved");
    } else {
        set_status(err->message);
        g_error_free(err);
    }
    g_free(path);
    g_free(text);
}

int main(int argc, char **argv)
{
    GtkWidget *box, *row1, *row2, *scroll;
    GtkWidget *make_btn, *decode_btn, *decode_file_btn, *copy_btn, *save_btn;

    gtk_init(&argc, &argv);

    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "fatlink");
    gtk_window_set_default_size(GTK_WINDOW(window), 500, 400);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);
    gtk_container_add(GTK_CONTAINER(window), box);

    gtk_box_pack_start(GTK_BOX(box), gtk_label_new("link:"), FALSE, FALSE, 0);
    url_entry = gtk_entry_new();
    gtk_box_pack_start(GTK_BOX(box), url_entry, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), gtk_label_new("times longer:"), FALSE,
                       FALSE, 0);
    mult_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(mult_entry), "2");
    gtk_box_pack_start(GTK_BOX(box), mult_entry, FALSE, FALSE, 0);

    make_btn = gtk_button_new_with_label("make fat");
    decode_btn = gtk_button_new_with_label("decode");
    decode_file_btn = gtk_button_new_with_label("decode from file");
    copy_btn = gtk_button_new_with_label("copy");
    save_btn = gtk_button_new_with_label("save to file");
    g_signal_connect(make_btn, "clicked", G_CALLBACK(on_make), NULL);
    g_signal_connect(decode_btn, "clicked", G_CALLBACK(on_decode), NULL);
    g_signal_connect(decode_file_btn, "clicked", G_CALLBACK(on_decode_file),
                     NULL);
    g_signal_connect(copy_btn, "clicked", G_CALLBACK(on_copy), NULL);
    g_signal_connect(save_btn, "clicked", G_CALLBACK(on_save), NULL);

    row1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(row1), make_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row1), decode_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row1), decode_file_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), row1, FALSE, FALSE, 0);

    row2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(row2), copy_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row2), save_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), row2, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box),
                       gtk_label_new("result (paste a fat link here to decode):"),
                       FALSE, FALSE, 0);
    scroll = gtk_scrolled_window_new(NULL, NULL);
    result_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(result_view), GTK_WRAP_CHAR);
    gtk_container_add(GTK_CONTAINER(scroll), result_view);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);

    status = gtk_label_new("");
    gtk_box_pack_start(GTK_BOX(box), status, FALSE, FALSE, 0);

    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}
