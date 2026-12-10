// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 UNAVAILABLE MARK COMPONENT

 The red link-slash mark of a page widget whose entity is unavailable, in the top right corner of its parent, 10 px
 from the edges as in the web configurator's page preview. Declare it last, so it is drawn above the widget.

 ********************************************************************
 CONFIGURABLE PROPERTIES AND OVERRIDES:
 ********************************************************************
 - entityId: the entity whose availability is shown; empty: no mark
**/

import QtQuick 2.15

import Entity.Controller 1.0

import "qrc:/components" as Components

Components.Icon {
    id: unavailableMark

    property string entityId: ""
    property QtObject entityObj: null

    function ensureEntityLoaded() {
        entityObj = entityId !== "" ? EntityController.get(entityId) : null;
        if (!entityObj && entityId !== "") {
            EntityController.load(entityId);
        }
    }

    anchors { top: parent.top; topMargin: 10; right: parent.right; rightMargin: 10 }
    color: colors.red
    icon: "uc:link-slash"
    size: ui.unavailableMarkSize
    visible: entityObj !== null && !entityObj.enabled

    Component.onCompleted: ensureEntityLoaded()
    onEntityIdChanged: ensureEntityLoaded()

    Connections {
        target: EntityController
        ignoreUnknownSignals: true

        function onEntityLoaded(success, loadedId) {
            if (success && loadedId === unavailableMark.entityId) {
                unavailableMark.entityObj = EntityController.get(loadedId);
            }
        }
    }
}
