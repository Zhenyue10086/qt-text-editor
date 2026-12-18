TEMPLATE = subdirs
CONFIG += ordered

SUBDIRS += \
    chatcommon \
    chatserver \
    chatclient

chatserver.depends = chatcommon
chatclient.depends = chatcommon
