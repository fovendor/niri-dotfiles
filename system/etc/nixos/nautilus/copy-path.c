#include <gtk/gtk.h>
#include <nautilus-extension.h>

typedef struct {
  GObject parent_instance;
} CopyPathProvider;

typedef struct {
  GObjectClass parent_class;
} CopyPathProviderClass;

static void copy_path_menu_provider_init (NautilusMenuProviderInterface *iface);

G_DEFINE_DYNAMIC_TYPE_EXTENDED (
  CopyPathProvider,
  copy_path_provider,
  G_TYPE_OBJECT,
  0,
  G_IMPLEMENT_INTERFACE_DYNAMIC (NAUTILUS_TYPE_MENU_PROVIDER, copy_path_menu_provider_init))

static GType provider_type;

static void
append_location (GString *text, GFile *location)
{
  if (location == NULL) {
    return;
  }

  g_autofree char *path = g_file_get_path (location);
  g_autofree char *utf8_path = path != NULL ? g_filename_to_utf8 (path, -1, NULL, NULL, NULL) : NULL;
  g_autofree char *uri = utf8_path == NULL ? g_file_get_uri (location) : NULL;

  if (text->len > 0) {
    g_string_append_c (text, '\n');
  }
  g_string_append (text, utf8_path != NULL ? utf8_path : uri);
}

static void
append_selection (GString *text, const GList *files)
{
  for (const GList *entry = files; entry != NULL; entry = entry->next) {
    g_autoptr (GFile) location = nautilus_file_info_get_location (NAUTILUS_FILE_INFO (entry->data));
    append_location (text, location);
  }
}

static void
copy_current_path (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
  GtkApplication *application = GTK_APPLICATION (user_data);
  GtkWindow *window = gtk_application_get_active_window (application);
  g_autoptr (GObject) slot = NULL;

  if (window == NULL || g_object_class_find_property (G_OBJECT_GET_CLASS (window), "active-slot") == NULL) {
    return;
  }

  g_object_get (window, "active-slot", &slot, NULL);
  if (slot == NULL) {
    return;
  }

  const GList *files = NULL;
  g_autoptr (GString) text = g_string_new (NULL);
  /* The slot owns this list. Read it synchronously while the slot is held. */
  g_object_get (slot, "selection", &files, NULL);
  if (files != NULL) {
    append_selection (text, files);
  } else {
    g_autoptr (GFile) location = NULL;
    g_object_get (slot, "location", &location, NULL);
    append_location (text, location);
  }
  if (text->len > 0) {
    gdk_clipboard_set_text (gtk_widget_get_clipboard (GTK_WIDGET (window)), text->str);
  }
}

static void
activate_menu_item (NautilusMenuItem *item, gpointer user_data)
{
  GdkDisplay *display = gdk_display_get_default ();
  if (display != NULL) {
    gdk_clipboard_set_text (gdk_display_get_clipboard (display), g_object_get_data (G_OBJECT (item), "copy-path-text"));
  }
}

static GList *
make_menu_item (const char *id, GString *text)
{
  if (text->len == 0) {
    return NULL;
  }

  NautilusMenuItem *item = nautilus_menu_item_new (
    id,
    "Copy path",
    "Copy the full path",
    NULL);

  g_object_set_data_full (G_OBJECT (item), "copy-path-text", g_strdup (text->str), g_free);
  g_signal_connect (item, "activate", G_CALLBACK (activate_menu_item), NULL);
  return g_list_append (NULL, item);
}

static GList *
get_file_items (NautilusMenuProvider *provider, GList *files)
{
  g_autoptr (GString) text = g_string_new (NULL);
  append_selection (text, files);
  return make_menu_item ("CopyPath::selection", text);
}

static GList *
get_background_items (NautilusMenuProvider *provider, NautilusFileInfo *folder)
{
  if (folder == NULL) {
    return NULL;
  }
  g_autoptr (GFile) location = nautilus_file_info_get_location (folder);
  g_autoptr (GString) text = g_string_new (NULL);
  append_location (text, location);
  return make_menu_item ("CopyPath::directory", text);
}

static void
copy_path_menu_provider_init (NautilusMenuProviderInterface *iface)
{
  iface->get_file_items = get_file_items;
  iface->get_background_items = get_background_items;
}

static void copy_path_provider_class_init (CopyPathProviderClass *klass) {}
static void copy_path_provider_class_finalize (CopyPathProviderClass *klass) {}
static void copy_path_provider_init (CopyPathProvider *provider) {}

void
nautilus_module_initialize (GTypeModule *module)
{
  copy_path_provider_register_type (module);
  provider_type = copy_path_provider_get_type ();

  GtkApplication *application = GTK_APPLICATION (g_application_get_default ());
  g_autoptr (GSimpleAction) action = g_simple_action_new ("copy-current-path", NULL);
  const char *accelerators[] = { "<Control><Shift>c", "<Control><Shift>Cyrillic_es", NULL };

  g_signal_connect (action, "activate", G_CALLBACK (copy_current_path), application);
  g_action_map_add_action (G_ACTION_MAP (application), G_ACTION (action));
  gtk_application_set_accels_for_action (application, "app.copy-current-path", accelerators);
}

void nautilus_module_shutdown (void) {}

void
nautilus_module_list_types (const GType **types, int *num_types)
{
  *types = &provider_type;
  *num_types = 1;
}
