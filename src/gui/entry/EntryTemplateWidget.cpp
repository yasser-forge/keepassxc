/*
 *  Copyright (C) 2026 KeePassXC Team <team@keepassxc.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 2 or (at your option)
 *  version 3 of the License.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "EntryTemplateWidget.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/Config.h"
#include "core/CustomData.h"
#include "core/Entry.h"
#include "core/EntryAttributes.h"
#include "gui/DatabaseIcons.h"
#include "gui/Icons.h"

EntryTemplateWidget::EntryTemplateWidget(QWidget* parent)
    : QWidget(parent)
    , m_templateCombo(new QComboBox(this))
    , m_fieldsBox(new QGroupBox(this))
    , m_fieldsLayout(new QFormLayout(m_fieldsBox))
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    const QList<EntryTemplateDefinition> templates = EntryTemplates::allTemplates();
    bool addedPrimarySeparator = false;
    EntryTemplateCategory lastCategory = EntryTemplateCategory::Primary;

    for (const auto& def : templates) {
        if (def.id == EntryTemplateId::Standard) {
            m_templateCombo->addItem(QIcon(databaseIcons()->icon(def.iconNumber)), def.name, static_cast<int>(def.id));
            continue;
        }
        if (!addedPrimarySeparator) {
            m_templateCombo->insertSeparator(m_templateCombo->count());
            addedPrimarySeparator = true;
            lastCategory = def.category;
        } else if (def.category != lastCategory) {
            m_templateCombo->insertSeparator(m_templateCombo->count());
            lastCategory = def.category;
        }
        m_templateCombo->addItem(QIcon(databaseIcons()->icon(def.iconNumber)), def.name, static_cast<int>(def.id));
    }
    mainLayout->addWidget(m_templateCombo);

    m_fieldsLayout->setContentsMargins(8, 8, 8, 8);
    m_fieldsLayout->setSpacing(6);
    m_fieldsBox->setVisible(false);
    mainLayout->addWidget(m_fieldsBox);

    connect(m_templateCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &EntryTemplateWidget::onTemplateComboChanged);
}

EntryTemplateWidget::~EntryTemplateWidget() = default;

void EntryTemplateWidget::setEntry(Entry* entry, EntryAttributes* attributes, CustomData* customData)
{
    m_entry = entry;
    m_attributes = attributes;
    m_customData = customData;

    m_suppressSignals = true;
    EntryTemplateId detected = EntryTemplates::fromCustomData(m_customData);
    if (detected == EntryTemplateId::Standard) {
        detected = EntryTemplates::detectFromAttributes(m_attributes);
    }
    m_currentTemplate = detected;

    const int comboIndex = m_templateCombo->findData(static_cast<int>(m_currentTemplate));
    if (comboIndex >= 0) {
        m_templateCombo->setCurrentIndex(comboIndex);
    }
    rebuildFields();
    m_suppressSignals = false;
}

void EntryTemplateWidget::syncFromAttributes()
{
    if (!m_attributes) {
        return;
    }
    m_suppressSignals = true;
    for (auto it = m_fieldEdits.cbegin(); it != m_fieldEdits.cend(); ++it) {
        if (it.value()) {
            it.value()->setText(m_attributes->value(it.key()));
        }
    }
    for (auto it = m_multilineEdits.cbegin(); it != m_multilineEdits.cend(); ++it) {
        if (it.value()) {
            it.value()->setPlainText(m_attributes->value(it.key()));
        }
    }
    m_suppressSignals = false;
}

void EntryTemplateWidget::setReadOnly(bool readOnly)
{
    m_readOnly = readOnly;
    m_templateCombo->setEnabled(!readOnly);
    for (QLineEdit* edit : asConst(m_fieldEdits)) {
        if (edit) {
            edit->setReadOnly(readOnly);
        }
    }
    for (QPlainTextEdit* edit : asConst(m_multilineEdits)) {
        if (edit) {
            edit->setReadOnly(readOnly);
        }
    }
}

void EntryTemplateWidget::clear()
{
    m_entry.clear();
    m_attributes.clear();
    m_customData.clear();
    m_currentTemplate = EntryTemplateId::Standard;

    m_suppressSignals = true;
    m_templateCombo->setCurrentIndex(0);
    rebuildFields();
    m_suppressSignals = false;
}

EntryTemplateId EntryTemplateWidget::currentTemplate() const
{
    return m_currentTemplate;
}

void EntryTemplateWidget::onTemplateComboChanged(int index)
{
    if (m_suppressSignals || index < 0) {
        return;
    }

    const QVariant data = m_templateCombo->itemData(index);
    if (!data.isValid()) {
        return;
    }

    const auto newId = static_cast<EntryTemplateId>(data.toInt());
    if (newId == m_currentTemplate) {
        return;
    }

    m_currentTemplate = newId;
    EntryTemplates::saveToCustomData(m_customData, m_currentTemplate);

    m_suppressSignals = true;
    rebuildFields();
    m_suppressSignals = false;

    emit templateChanged(m_currentTemplate);
    emit templateModified();
}

void EntryTemplateWidget::rebuildFields()
{
    m_fieldEdits.clear();
    m_multilineEdits.clear();
    m_lastAutoBrand.clear();
    while (m_fieldsLayout->rowCount() > 0) {
        m_fieldsLayout->removeRow(0);
    }

    const EntryTemplateDefinition def = EntryTemplates::definition(m_currentTemplate);
    if (def.fields.isEmpty()) {
        m_fieldsBox->setVisible(false);
        return;
    }

    m_fieldsBox->setTitle(def.name);
    m_fieldsBox->setVisible(true);

    const bool hideProtected = config()->get(Config::Security_PasswordsHidden).toBool();

    for (const auto& field : def.fields) {
        const QString initialValue = m_attributes ? m_attributes->value(field.key) : QString();

        if (field.isMultiline) {
            auto* textEdit = new QPlainTextEdit(m_fieldsBox);
            textEdit->setPlaceholderText(field.placeholder);
            textEdit->setReadOnly(m_readOnly);
            textEdit->setTabChangesFocus(true);
            textEdit->setMaximumHeight(68);
            textEdit->setPlainText(initialValue);

            if (field.isProtected) {
                auto* rowWidget = new QWidget(m_fieldsBox);
                auto* rowLayout = new QHBoxLayout(rowWidget);
                rowLayout->setContentsMargins(0, 0, 0, 0);
                rowLayout->setSpacing(4);

                const bool startVisible = !hideProtected || initialValue.isEmpty();
                textEdit->setVisible(startVisible);

                auto* toggleButton = new QToolButton(rowWidget);
                toggleButton->setCheckable(true);
                toggleButton->setChecked(startVisible);
                toggleButton->setIcon(icons()->onOffIcon(QStringLiteral("password-show"), startVisible));
                toggleButton->setToolTip(tr("Show / hide %1").arg(field.label));
                toggleButton->setIconSize({14, 14});
                connect(toggleButton, &QToolButton::toggled, textEdit, [textEdit, toggleButton](bool visible) {
                    textEdit->setVisible(visible);
                    toggleButton->setIcon(icons()->onOffIcon(QStringLiteral("password-show"), visible));
                });

                rowLayout->addWidget(toggleButton, 0, Qt::AlignTop);
                rowLayout->addWidget(textEdit, 1);
                m_fieldsLayout->addRow(field.label + QStringLiteral(":"), rowWidget);
            } else {
                m_fieldsLayout->addRow(field.label + QStringLiteral(":"), textEdit);
            }

            m_multilineEdits.insert(field.key, textEdit);
            connect(textEdit, &QPlainTextEdit::textChanged, this, [this, field, textEdit] {
                if (!m_suppressSignals) {
                    updateFieldAttribute(field, textEdit->toPlainText());
                }
            });
            continue;
        }

        auto* edit = new QLineEdit(m_fieldsBox);
        edit->setPlaceholderText(field.placeholder);
        edit->setReadOnly(m_readOnly);
        edit->setText(initialValue);

        QToolButton* expirySyncButton = nullptr;
        const bool isExpiryField = EntryTemplates::isExpiryFieldKey(field.key);

        if (field.isProtected) {
            auto* rowWidget = new QWidget(m_fieldsBox);
            auto* rowLayout = new QHBoxLayout(rowWidget);
            rowLayout->setContentsMargins(0, 0, 0, 0);
            rowLayout->setSpacing(4);

            edit->setEchoMode(hideProtected ? QLineEdit::Password : QLineEdit::Normal);

            auto* toggleButton = new QToolButton(rowWidget);
            toggleButton->setCheckable(true);
            toggleButton->setChecked(!hideProtected);
            toggleButton->setIcon(icons()->onOffIcon(QStringLiteral("password-show"), !hideProtected));
            toggleButton->setToolTip(tr("Show / hide %1").arg(field.label));
            toggleButton->setIconSize({14, 14});
            connect(toggleButton, &QToolButton::toggled, edit, [edit, toggleButton](bool visible) {
                edit->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
                toggleButton->setIcon(icons()->onOffIcon(QStringLiteral("password-show"), visible));
            });

            rowLayout->addWidget(edit, 1);
            rowLayout->addWidget(toggleButton, 0);
            m_fieldsLayout->addRow(field.label + QStringLiteral(":"), rowWidget);
        } else if (isExpiryField) {
            auto* rowWidget = new QWidget(m_fieldsBox);
            auto* rowLayout = new QHBoxLayout(rowWidget);
            rowLayout->setContentsMargins(0, 0, 0, 0);
            rowLayout->setSpacing(4);

            expirySyncButton = new QToolButton(rowWidget);
            expirySyncButton->setText(tr("Sync Expiry"));
            expirySyncButton->setToolTip(tr("Set the entry expiration date from this field"));
            expirySyncButton->setEnabled(!m_readOnly && EntryTemplates::parseExpiryDate(initialValue).isValid());
            connect(expirySyncButton, &QToolButton::clicked, this, [this, edit] {
                const QDateTime dt = EntryTemplates::parseExpiryDate(edit->text());
                if (dt.isValid()) {
                    emit expirySyncRequested(dt);
                }
            });

            rowLayout->addWidget(edit, 1);
            rowLayout->addWidget(expirySyncButton, 0);
            m_fieldsLayout->addRow(field.label + QStringLiteral(":"), rowWidget);
        } else {
            m_fieldsLayout->addRow(field.label + QStringLiteral(":"), edit);
        }

        m_fieldEdits.insert(field.key, edit);
        connect(edit, &QLineEdit::textChanged, this, [this, field, expirySyncButton](const QString& text) {
            if (expirySyncButton) {
                expirySyncButton->setEnabled(!m_readOnly && EntryTemplates::parseExpiryDate(text).isValid());
            }
            if (!m_suppressSignals) {
                updateFieldAttribute(field, text);
                if (m_currentTemplate == EntryTemplateId::CreditCard && field.key == QStringLiteral("Card Number")) {
                    auto* brandEdit = m_fieldEdits.value(QStringLiteral("Brand"), nullptr);
                    if (brandEdit && !brandEdit->isReadOnly()) {
                        const QString currentBrand = brandEdit->text().trimmed();
                        if (currentBrand.isEmpty() || currentBrand == m_lastAutoBrand) {
                            const QString detected = EntryTemplates::detectCardBrand(text);
                            m_lastAutoBrand = detected;
                            if (currentBrand != detected) {
                                brandEdit->setText(detected);
                            }
                        }
                    }
                }
            }
        });
    }
}

void EntryTemplateWidget::updateFieldAttribute(const EntryTemplateField& field, const QString& value)
{
    if (!m_attributes) {
        return;
    }

    if (value.isEmpty()) {
        m_attributes->remove(field.key);
    } else {
        m_attributes->set(field.key, value, field.isProtected);
    }
    emit templateModified();
}
