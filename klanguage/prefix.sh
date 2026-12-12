export PATH=/opt/kdevelop/bin:$PATH

# LD_LIBRARY_PATH only needed if you are building without rpath
# export LD_LIBRARY_PATH=/opt/kdevelop/lib64:$LD_LIBRARY_PATH

export XDG_DATA_DIRS=/opt/kdevelop/share:${XDG_DATA_DIRS:-/usr/local/share/:/usr/share/}
export XDG_CONFIG_DIRS=/opt/kdevelop/etc/xdg:${XDG_CONFIG_DIRS:-/etc/xdg}

export QT_PLUGIN_PATH=/opt/kdevelop/lib64/plugins:$QT_PLUGIN_PATH
export QML2_IMPORT_PATH=/opt/kdevelop/lib64/qml:$QML2_IMPORT_PATH
