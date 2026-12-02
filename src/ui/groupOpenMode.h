// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>

namespace uc {
namespace ui {

/**
 * @brief Which groups open as a page of their own instead of opening in the list.
 *
 * A display preference, kept by the UI on the remote rather than by the core, with the selection
 * fill strength as the precedent (ADR 0021): the core's group is a named, ordered list of entities
 * and knows nothing about how a tile shows it (ADR 0005). See openspec/changes/casa-home-screen, D2.
 *
 * Held as the ids of the groups that open as a page, so the default - opening in the list, as every
 * group does today - needs nothing stored at all. Free functions, so the rules can be tested without
 * a QSettings (ADR 0009, ADR 0012).
 */
namespace groupOpenMode {

/// Whether this group opens as a page. A group nothing is stored for opens in the list.
inline bool opensAsPage(const QStringList& asPage, const QString& groupId) {
    return !groupId.isEmpty() && asPage.contains(groupId);
}

/// The stored ids after setting one group's mode. Setting the mode it already has changes nothing.
inline QStringList withMode(const QStringList& asPage, const QString& groupId, bool opensAsPage) {
    if (groupId.isEmpty()) {
        return asPage;
    }

    QStringList result = asPage;

    if (opensAsPage) {
        if (!result.contains(groupId)) {
            result.append(groupId);
        }
    } else {
        result.removeAll(groupId);
    }

    return result;
}

/**
 * @brief The stored ids with everything the core no longer has removed.
 *
 * A deleted group must not leave its preference behind to be inherited by a later group that happens
 * to be given the same id, and the store must not grow over the life of the remote.
 */
inline QStringList pruned(const QStringList& asPage, const QStringList& knownGroupIds) {
    QStringList result;

    for (const QString& id : asPage) {
        if (knownGroupIds.contains(id) && !result.contains(id)) {
            result.append(id);
        }
    }

    return result;
}

}  // namespace groupOpenMode
}  // namespace ui
}  // namespace uc
