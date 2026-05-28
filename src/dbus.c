#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <dbus/dbus.h>
#include "dbus.h"
#include "bluelight.h"
#include "cm.h"
#include "outputs.h"
#include "config.h"

DBusHandlerResult handle_message(DBusConnection *conn, DBusMessage *msg, void *user_data) {
    if (dbus_message_is_method_call(msg, "org.freedesktop.DBus.Properties", "Get")) {
        DBusMessageIter iter;
        if (!dbus_message_iter_init(msg, &iter) || dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
            return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

        const char *iface;
        dbus_message_iter_get_basic(&iter, &iface);
        dbus_message_iter_next(&iter);
        
        if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
            return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

        const char *prop;
        dbus_message_iter_get_basic(&iter, &prop);

        if (strcmp(iface, "org.WlrHdrCal") == 0 && strcmp(prop, "Temperature") == 0) {
            DBusMessage *reply = dbus_message_new_method_return(msg);
            DBusMessageIter reply_iter, var_iter;
            dbus_message_iter_init_append(reply, &reply_iter);
            dbus_message_iter_open_container(&reply_iter, DBUS_TYPE_VARIANT, "u", &var_iter);
            dbus_message_iter_append_basic(&var_iter, DBUS_TYPE_UINT32, &bluelight_temperature);
            dbus_message_iter_close_container(&reply_iter, &var_iter);

            dbus_connection_send(conn, reply, NULL);
            dbus_connection_flush(conn);
            dbus_message_unref(reply);

            printf("GetProperty Temperature: %u\n", bluelight_temperature);
            return DBUS_HANDLER_RESULT_HANDLED;
        }
    } else if (dbus_message_is_method_call(msg, "org.freedesktop.DBus.Properties", "Set")) {
        DBusMessageIter iter;
        if (!dbus_message_iter_init(msg, &iter) || dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
            return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

        const char *iface;
        dbus_message_iter_get_basic(&iter, &iface);
        dbus_message_iter_next(&iter);

        if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING) {
            return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
        }

        const char *prop;
        dbus_message_iter_get_basic(&iter, &prop);
        dbus_message_iter_next(&iter);

        if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_VARIANT) {
            return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
        }

        DBusMessageIter var_iter;
        dbus_message_iter_recurse(&iter, &var_iter);

        if (strcmp(iface, "org.WlrHdrCal") == 0 && strcmp(prop, "Temperature") == 0) {
            if (dbus_message_iter_get_arg_type(&var_iter) == DBUS_TYPE_UINT32) {
                uint32_t new_temperature;
                dbus_message_iter_get_basic(&var_iter, &new_temperature);
                bluelight_temperature = new_temperature;
                refresh_all_outputs();

                DBusMessage *reply = dbus_message_new_method_return(msg);
                dbus_connection_send(conn, reply, NULL);
                dbus_connection_flush(conn);
                dbus_message_unref(reply);

                printf("SetProperty Temperature <- %u\n", bluelight_temperature);
                return DBUS_HANDLER_RESULT_HANDLED;
            } else {
                DBusMessage *reply = dbus_message_new_error(msg, DBUS_ERROR_INVALID_ARGS, "Expected uint32");
                dbus_connection_send(conn, reply, NULL);
                dbus_connection_flush(conn);
                dbus_message_unref(reply);
                return DBUS_HANDLER_RESULT_HANDLED;
            }
        }
    } else if (dbus_message_is_method_call(msg, "org.freedesktop.DBus.Properties", "GetAll")) {
        DBusMessageIter iter;
        if (!dbus_message_iter_init(msg, &iter) || dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING) {
            return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
        }

        const char *iface;
        dbus_message_iter_get_basic(&iter, &iface);

        if (strcmp(iface, "org.WlrHdrCal") == 0) {
            DBusMessage *reply = dbus_message_new_method_return(msg);
            DBusMessageIter reply_iter, dict_iter, dict_entry_iter, var_iter;

            dbus_message_iter_init_append(reply, &reply_iter);
            dbus_message_iter_open_container(&reply_iter, DBUS_TYPE_ARRAY, "{sv}", &dict_iter);
            dbus_message_iter_open_container(&dict_iter, DBUS_TYPE_DICT_ENTRY, NULL, &dict_entry_iter);
            const char *prop_name = "Temperature";
            dbus_message_iter_append_basic(&dict_entry_iter, DBUS_TYPE_STRING, &prop_name);
            dbus_message_iter_open_container(&dict_entry_iter, DBUS_TYPE_VARIANT, "u", &var_iter);
            dbus_message_iter_append_basic(&var_iter, DBUS_TYPE_UINT32, &bluelight_temperature);
            dbus_message_iter_close_container(&dict_entry_iter, &var_iter);
            dbus_message_iter_close_container(&dict_iter, &dict_entry_iter);
            dbus_message_iter_close_container(&reply_iter, &dict_iter);

            dbus_connection_send(conn, reply, NULL);
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
            return DBUS_HANDLER_RESULT_HANDLED;
        }
    } else if (dbus_message_is_method_call(msg, "org.WlrHdrCal", "ReloadConfig")) {
        output_config *new_cfg = NULL;
        int new_sz = config_read(&new_cfg);
        if (new_sz < 0) {
            fprintf(stderr, "Failed to reload config\n");
            DBusMessage *reply = dbus_message_new_error(msg, DBUS_ERROR_FAILED, "Failed to read config file");
            dbus_connection_send(conn, reply, NULL);
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
        } else {
            config_free(cfg);
            cfg = new_cfg;
            config_sz = new_sz;
            printf("Config reloaded\n");
            refresh_all_outputs();
            DBusMessage *reply = dbus_message_new_method_return(msg);
            dbus_connection_send(conn, reply, NULL);
            dbus_connection_flush(conn);
            dbus_message_unref(reply);
        }
        return DBUS_HANDLER_RESULT_HANDLED;
    }

    return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
}

DBusConnection *setup_dbus() {
    DBusError err;
    dbus_error_init(&err);

    DBusConnection *conn = dbus_bus_get(DBUS_BUS_SESSION, &err);

    if (!conn) {
        fprintf(stderr, "Connection failed: %s\n", err.message);
        return NULL;
    }

    int ret = dbus_bus_request_name(conn, "org.WlrHdrCal", DBUS_NAME_FLAG_REPLACE_EXISTING, &err);

    if (ret != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER) {
        fprintf(stderr, "Failed to request name\n");
        return NULL;
    }

    DBusObjectPathVTable vtable = {
        .message_function = handle_message,
    };

    if (!dbus_connection_register_object_path(conn, "/", &vtable, NULL)) {
        fprintf(stderr, "Failed to register object path\n");
        return NULL;
    }

    return conn;
}