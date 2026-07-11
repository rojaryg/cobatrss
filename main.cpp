#include <QApplication>
#include <QWidget>
#include <QPushButton>
#include <QListWidget>       
#include <QStackedWidget>    
#include <QLineEdit>
#include <QTextEdit>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPoint>
#include <QMouseEvent>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QProcess>
#include <QUrl>
#include <QMessageBox>
#include <QVector>
#include <QPainter>
#include <QFileDialog>
#include <QIcon>
#include <QPixmap>
#include <QTimer>
#include <QMenu>
#include <QGraphicsDropShadowEffect>
#include <QClipboard> 
#include <QKeyEvent>
#include <QScreen> 
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QEasingCurve>
#include <QFontMetrics>
#include <QSettings>
#include <QScrollArea>
#include <QWheelEvent>
#include <QScrollBar>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

/* =========================================================================
   1. DESIGN TOKENS 
   ========================================================================= */
struct ColorTokens {
    QString bgCanvas;
    QString bgSurface;
    QString bgHover;
    QString bgSelected;
    QString borderSubtle;
    QString textPrimary;
    QString textSecondary;
    QString textTertiary;
    QString accentBrand;
    QString textOnAccent;
};

class Theme {
public:
    static bool isDarkMode() {
        #ifdef _WIN32
        QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", QSettings::NativeFormat);
        if(settings.contains("AppsUseLightTheme")) {
            return settings.value("AppsUseLightTheme").toInt() == 0;
        }
        #endif
        return false;
    }

    static ColorTokens colors() {
        if (isDarkMode()) {
            return {
                "#1E1E20", "#28282B", "#323235", "#351E10",
                "#38383C", "#F2F2F3", "#B4B4B8", "#87878D",
                "#FF8F3D", "#1E0C02"
            };
        } else {
            return {
                "#FFFFFF", "#F7F7F8", "#F1F1F3", "#FFF3EA",
                "#E2E2E6", "#18181B", "#6B6B72", "#9A9AA2",
                "#F27A18", "#FFFFFF"
            };
        }
    }
};

namespace Tokens {
    const int Sp_Xs = 4;   const int Sp_Sm = 8;   const int Sp_Md = 12;
    const int Sp_Lg = 16;  const int Sp_Xl = 20;  const int Sp_Xxl = 24;
    const int Rad_Sm = 4;  const int Rad_Md = 6;  const int Rad_Lg = 8;
}

namespace FontTokens {
    const QString Family = "'Inter', 'Segoe UI', sans-serif";
    const QString SizeXs = "8pt"; const QString SizeSm = "9pt";  
    const QString SizeMd = "10pt"; const QString SizeLg = "12pt"; 
    const QString SizeXl = "16pt"; 
}

/* =========================================================================
   2. PURE VECTOR ICON ENGINE (LUCIDE INSPIRED - 100% SHARP)
   ========================================================================= */
class IconHelper {
public:
    static QString glyphForType(const QString& type) {
        if (type == "URL") return QString(QChar(0xE774));          
        if (type == "Application") return QString(QChar(0xE756));  
        if (type == "Bulk") return QString(QChar(0xE8FD));         
        if (type == "Snippet") return QString(QChar(0xE943));      
        return QString(QChar(0xE8A5));                             
    }

    static QIcon getIcon(const QString& path, const QString& type) {
        if (!path.isEmpty() && QFile::exists(path)) return QIcon(path);
        
        ColorTokens c = Theme::colors();
        int size = 32; 
        qreal dpr = qApp->devicePixelRatio();
        QPixmap pixmap(qRound(size * dpr), qRound(size * dpr));
        pixmap.setDevicePixelRatio(dpr);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);
        
        p.setPen(QPen(QColor(c.borderSubtle), 1));
        p.setBrush(QColor(c.bgCanvas));
        p.drawRoundedRect(QRectF(1, 1, size-2, size-2), Tokens::Rad_Lg, Tokens::Rad_Lg);

        QFont iconFont("Segoe MDL2 Assets");
        iconFont.setPixelSize(16);
        iconFont.setHintingPreference(QFont::PreferNoHinting);
        p.setFont(iconFont);
        p.setPen(QColor(c.textPrimary));
        p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, glyphForType(type));
        p.end();
        return QIcon(pixmap);
    }
};

/* =========================================================================
   3. STORAGE MANAGER & STRUKTUR DATA
   ========================================================================= */
struct LauncherItem {
    QString name, type, value, iconPath, category; 
};

struct LauncherData {
    QStringList categories;
    QVector<LauncherItem> items;
};

class StorageManager {
public:
    static LauncherData loadData(const QString& filePath) {
        LauncherData data;
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            data.categories.append("Default"); 
            return data;
        }

        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        file.close();

        if (doc.isObject()) {
            QJsonObject root = doc.object();
            QJsonArray cats = root["categories"].toArray();
            for (const QJsonValue& cVal : cats) {
                if (cVal.isString()) data.categories.append(cVal.toString());
                else if (cVal.isObject()) data.categories.append(cVal.toObject()["name"].toString());
            }
            
            QJsonArray itemsArr = root["items"].toArray();
            for (const QJsonValue& val : itemsArr) {
                QJsonObject obj = val.toObject();
                QString cat = obj["category"].toString();
                if (!data.categories.contains(cat)) data.categories.append(cat);
                data.items.append(LauncherItem{obj["name"].toString(), obj["type"].toString(), obj["value"].toString(), obj["iconPath"].toString(), cat});
            }
        }
        if (data.categories.isEmpty()) data.categories.append("Default");
        return data;
    }

    static void saveData(const QString& filePath, const LauncherData& data) {
        QJsonObject root;
        QJsonArray catsArr;
        for (const auto& c : data.categories) catsArr.append(c);
        root["categories"] = catsArr;

        QJsonArray itemsArr;
        for (const auto& item : data.items) {
            QJsonObject obj;
            obj["name"] = item.name; obj["type"] = item.type; obj["value"] = item.value;
            obj["iconPath"] = item.iconPath; obj["category"] = item.category;
            itemsArr.append(obj);
        }
        root["items"] = itemsArr;

        QFile file(filePath);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(QJsonDocument(root).toJson());
            file.close();
        }
    }
};

bool g_blockAutoQuit = true;

/* =========================================================================
   4. DIALOG INPUT
   ========================================================================= */
class AddEditCategoryDialog : public QDialog {
    Q_OBJECT
private:
    QLineEdit *nameInput;
public:
    explicit AddEditCategoryDialog(QWidget *parent = nullptr, const QString& title = "Tambah Section", const QString& existingName = "") : QDialog(parent) {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(320, 180); 
        
        ColorTokens c = Theme::colors();
        QVBoxLayout *outerLayout = new QVBoxLayout(this);
        outerLayout->setContentsMargins(10, 10, 10, 10);
        
        QFrame *bgFrame = new QFrame(this);
        bgFrame->setStyleSheet(QString("QFrame { background-color: %1; border: 1px solid %2; border-radius: %3px; font-family: %4; }")
            .arg(c.bgCanvas, c.borderSubtle).arg(Tokens::Rad_Lg).arg(FontTokens::Family));
        
        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(bgFrame);
        shadow->setBlurRadius(20); shadow->setColor(QColor(0, 0, 0, 60)); shadow->setOffset(0, 4);
        bgFrame->setGraphicsEffect(shadow);

        QVBoxLayout *mainLayout = new QVBoxLayout(bgFrame);
        mainLayout->setContentsMargins(Tokens::Sp_Xl, Tokens::Sp_Xl, Tokens::Sp_Xl, Tokens::Sp_Xl);
        mainLayout->setSpacing(Tokens::Sp_Md);

        QLabel *l1 = new QLabel(title + ":", bgFrame); 
        l1->setStyleSheet(QString("color: %1; font-size: %2; font-weight: 600; letter-spacing: 0.3px; border: none;").arg(c.textSecondary, FontTokens::SizeSm));
        mainLayout->addWidget(l1);
        
        nameInput = new QLineEdit(bgFrame);
        nameInput->setText(existingName);
        nameInput->setStyleSheet(QString("background-color: %1; border: 1px solid %2; border-radius: %3px; padding: %4px; color: %5; font-size: %6;")
            .arg(c.bgSurface, c.borderSubtle).arg(Tokens::Rad_Md).arg(Tokens::Sp_Sm).arg(c.textPrimary, FontTokens::SizeMd));
        mainLayout->addWidget(nameInput);

        QHBoxLayout *btnLayout = new QHBoxLayout();
        btnLayout->setContentsMargins(0, Tokens::Sp_Sm, 0, 0);
        QPushButton *cancelBtn = new QPushButton("Batal", bgFrame);
        cancelBtn->setStyleSheet(QString("background-color: transparent; border: none; color: %1; font-weight: bold; padding: 8px 16px; letter-spacing: 0.3px;").arg(c.textSecondary));
        
        QPushButton *saveBtn = new QPushButton("Simpan", bgFrame);
        saveBtn->setStyleSheet(QString("background-color: %1; color: %2; border: none; border-radius: %3px; padding: 8px 20px; font-weight: bold; letter-spacing: 0.3px;")
            .arg(c.accentBrand, c.textOnAccent).arg(Tokens::Rad_Md));
        
        saveBtn->setDefault(true); 

        btnLayout->addStretch();
        btnLayout->addWidget(cancelBtn);
        btnLayout->addWidget(saveBtn);
        mainLayout->addLayout(btnLayout);
        outerLayout->addWidget(bgFrame);

        connect(saveBtn, &QPushButton::clicked, this, [this]() {
            if (getName().isEmpty()) {
                g_blockAutoQuit = true;
                QMessageBox::warning(this, "Validasi", "Nama section tidak boleh kosong.");
                QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
            } else {
                accept();
            }
        });
        connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    }
    QString getName() const { return nameInput->text().trimmed(); }
};

/* =========================================================================
   5. MAIN WINDOW
   ========================================================================= */
class MainWindow : public QWidget {
    Q_OBJECT
private:
    QString m_jsonPath;
    LauncherData m_data;
    QString m_currentCategory;

    QFrame *m_bgContainer;
    QListWidget *m_catList;
    QListWidget *m_listWidget;   
    QStackedWidget *m_listStack;
    QStackedWidget *m_previewStack; 
    QLabel *m_previewIconLbl;
    QLabel *m_previewTitleLbl;
    QLabel *m_previewTypeLbl;
    QTextEdit *m_previewValue;
    QPushButton *m_settingsBtn;
    QLabel *m_addShortcutLabel;
    QWidget *m_editorPage;
    QLineEdit *m_editorNameInput;
    QString m_editorSelectedType;
    QTextEdit *m_editorValueInput;
    QLineEdit *m_editorIconInput;
    QVector<QPushButton*> m_editorTypeBtns;
    bool m_itemEditorOpen = false;
    int m_editingItemIndex = -1;
    // m_oldCategoryName dan m_categoryEditCommit dihapus — edit category kini pakai dialog

    static const int SHADOW_MARGIN = 32; 
    bool m_isClosing = false, m_dragging = false; QPoint m_dragPosition;

    bool isDefaultCategory(const QString& cat) const {
        return m_data.categories.indexOf(cat) == 0;
    }

    void setEditorType(const QString& type) {
        m_editorSelectedType = type;
        for (auto* btn : m_editorTypeBtns) btn->setChecked(btn->property("typeKey").toString() == type);
    }

    void openItemEditor(int itemIndex = -1) {
        if (!m_editorPage) return;

        m_itemEditorOpen = true;
        m_editingItemIndex = itemIndex;

        if (itemIndex >= 0 && itemIndex < m_data.items.size()) {
            const LauncherItem& item = m_data.items[itemIndex];
            m_editorNameInput->setText(item.name);
            setEditorType(item.type.isEmpty() ? "URL" : item.type);
            m_editorValueInput->setPlainText(item.value);
            m_editorIconInput->setText(item.iconPath);
        } else {
            m_editorNameInput->clear();
            setEditorType("URL");
            m_editorValueInput->clear();
            m_editorIconInput->clear();
        }

        m_previewStack->setCurrentIndex(2);
        QTimer::singleShot(0, this, [this]() {
            if (m_editorNameInput) m_editorNameInput->setFocus();
        });
    }

    void closeItemEditor(int selectIndex = -1) {
        m_itemEditorOpen = false;
        m_editingItemIndex = -1;
        refreshUI(selectIndex);
    }

    void saveItemEditor() {
        QString itemCat = m_currentCategory;
        if (m_editingItemIndex >= 0 && m_editingItemIndex < m_data.items.size()) {
            itemCat = m_data.items[m_editingItemIndex].category;
        }

        LauncherItem item{
            m_editorNameInput->text().trimmed(),
            m_editorSelectedType,
            m_editorValueInput->toPlainText(),
            m_editorIconInput->text(),
            itemCat
        };

        if (item.name.isEmpty()) {
            g_blockAutoQuit = true;
            QMessageBox::warning(this, "Validasi", "Nama shortcut tidak boleh kosong.");
            QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
            return;
        }

        int savedIndex;
        if (m_editingItemIndex >= 0 && m_editingItemIndex < m_data.items.size()) {
            m_data.items[m_editingItemIndex] = item;
            savedIndex = m_editingItemIndex;
        } else {
            m_data.items.append(item);
            savedIndex = m_data.items.size() - 1;
        }

        StorageManager::saveData(m_jsonPath, m_data);
        closeItemEditor(savedIndex);
    }

    void refreshCategories() {
        // Hitung font metrics untuk auto-sizing setiap pill
        QFont pillFont;
        pillFont.setFamilies(QStringList() << "Inter" << "Segoe UI" << "sans-serif");
        pillFont.setPixelSize(14);
        pillFont.setWeight(QFont::Bold);
        QFontMetrics fm(pillFont);

        m_catList->blockSignals(true);
        m_catList->clear();
        for (const auto& cat : m_data.categories) {
            QListWidgetItem* item = new QListWidgetItem(cat, m_catList);
            item->setTextAlignment(Qt::AlignCenter);
            // Auto-size: lebar pill = lebar teks (bold) + padding ekstra aman (22px tiap sisi)
            int textW = fm.horizontalAdvance(cat);
            int pillW = qMax(64, textW + 44);
            item->setSizeHint(QSize(pillW, 36));
            if (cat == m_currentCategory) {
                item->setSelected(true);
                m_catList->setCurrentItem(item);
            }
        }

        // Pill "+" di ujung daftar section — klik untuk tambah section baru
        ColorTokens c = Theme::colors();
        QListWidgetItem *addCatItem = new QListWidgetItem(m_catList);
        addCatItem->setFlags(Qt::ItemIsEnabled);
        addCatItem->setSizeHint(QSize(36, 36));
        QPushButton *addCatBtn = new QPushButton("+", m_catList);
        addCatBtn->setCursor(Qt::PointingHandCursor);
        addCatBtn->setFocusPolicy(Qt::NoFocus);
        addCatBtn->setFixedSize(36, 36);
        QFont plusFont; plusFont.setBold(true); plusFont.setPixelSize(15);
        addCatBtn->setFont(plusFont);
        addCatBtn->setStyleSheet(QString(
            "QPushButton { background-color: %1; border: none; border-radius: 18px; color: %2; }"
            "QPushButton:hover { background-color: %3; color: %4; }"
        ).arg(c.bgSelected, c.accentBrand, c.accentBrand, c.textOnAccent));
        connect(addCatBtn, &QPushButton::clicked, this, &MainWindow::addCategory);
        m_catList->setItemWidget(addCatItem, addCatBtn);
        m_catList->blockSignals(false);
        // Jangan refresh item list jika editor sedang terbuka
        if (!m_itemEditorOpen) {
            refreshUI();
        }
    }

    // Ganti section tanpa rebuild catList dari awal
    // direction: -1 = kiri, +1 = kanan
    void switchToCategory(int direction) {
        if (m_data.categories.isEmpty()) return;
        int current = m_data.categories.indexOf(m_currentCategory);
        int next = (current + direction + m_data.categories.size()) % m_data.categories.size();
        m_currentCategory = m_data.categories[next];
        m_catList->blockSignals(true);
        for (int i = 0; i < m_catList->count(); ++i) {
            QListWidgetItem *it = m_catList->item(i);
            bool sel = (it->text() == m_currentCategory);
            it->setSelected(sel);
            if (sel) { m_catList->setCurrentItem(it); m_catList->scrollToItem(it); }
        }
        m_catList->blockSignals(false);
        refreshUI();
        m_listWidget->setFocus();
    }

    // Navigasi atas/bawah di item list
    // direction: -1 = atas, +1 = bawah
    void navigateList(int direction) {
        if (m_itemEditorOpen || m_listWidget->count() == 0) return;
        int newRow = qBound(0, m_listWidget->currentRow() + direction, m_listWidget->count() - 1);
        m_listWidget->setCurrentRow(newRow); // triggers itemSelectionChanged -> updatePreviewPanel
        m_listWidget->setFocus();
    }

    void refreshUI(int preferredIndex = -1) {
        ColorTokens c = Theme::colors();
        m_listWidget->clear();
        // Jangan reset previewStack jika editor sedang terbuka
        if (!m_itemEditorOpen) {
            m_previewStack->setCurrentIndex(0);
        }

        int rowToSelect = -1;
        int row = 0;
        for (int i = 0; i < m_data.items.size(); ++i) {
            if (m_data.items[i].category == m_currentCategory) {
                QListWidgetItem *listItem = new QListWidgetItem(m_listWidget);
                listItem->setData(Qt::UserRole, i); 
                if (i == preferredIndex) rowToSelect = row;
                row++;
                
                QWidget *rowWidget = new QWidget();
                rowWidget->setAttribute(Qt::WA_TransparentForMouseEvents); 
                QHBoxLayout *rowLayout = new QHBoxLayout(rowWidget);
                rowLayout->setContentsMargins(Tokens::Sp_Sm, Tokens::Sp_Md, Tokens::Sp_Md, Tokens::Sp_Md);
                rowLayout->setSpacing(Tokens::Sp_Md);
                
                QFrame *indicator = new QFrame();
                indicator->setObjectName("indicator");
                indicator->setFixedSize(3, 18);
                indicator->setStyleSheet("background-color: transparent; border-radius: 1px;");
                
                QLabel *iconLbl = new QLabel();
                iconLbl->setPixmap(IconHelper::getIcon(m_data.items[i].iconPath, m_data.items[i].type).pixmap(32, 32));
                
                QVBoxLayout *textLayout = new QVBoxLayout();
                textLayout->setSpacing(4); 
                textLayout->setAlignment(Qt::AlignVCenter);
                
                QLabel *titleLbl = new QLabel(m_data.items[i].name);
                titleLbl->setStyleSheet(QString("font-weight: 500; color: %1; font-size: 14px; letter-spacing: 0.4px;").arg(c.textPrimary));
                
                textLayout->addWidget(titleLbl);
                rowLayout->addWidget(indicator, 0, Qt::AlignVCenter); 
                rowLayout->addWidget(iconLbl); rowLayout->addLayout(textLayout); rowLayout->addStretch();
                
                m_listWidget->setItemWidget(listItem, rowWidget);
                listItem->setSizeHint(QSize(0, 72)); 
            }
        }
        if (m_listWidget->count() > 0) {
            // Block signal agar setCurrentRow tidak memicu updatePreviewPanel dua kali
            m_listWidget->blockSignals(true);
            m_listWidget->setCurrentRow(rowToSelect >= 0 ? rowToSelect : 0);
            m_listWidget->blockSignals(false);
            m_listStack->setCurrentIndex(0);
            // Panggil updatePreviewPanel hanya sekali secara manual
            if (!m_itemEditorOpen) {
                updatePreviewPanel(m_listWidget->currentItem());
            }
        } else {
            if (!m_itemEditorOpen) {
                m_previewStack->setCurrentIndex(0);
            }
            m_listStack->setCurrentIndex(1);
        }
    }

    void updateSelectionIndicator() {
        ColorTokens c = Theme::colors();
        for(int i = 0; i < m_listWidget->count(); ++i) {
            QListWidgetItem* it = m_listWidget->item(i);
            QWidget* w = m_listWidget->itemWidget(it);
            if(w) {
                QFrame* ind = w->findChild<QFrame*>("indicator");
                if(ind) {
                    if(it->isSelected()) ind->setStyleSheet(QString("background-color: %1; border-radius: 1px;").arg(c.accentBrand));
                    else ind->setStyleSheet("background-color: transparent; border-radius: 1px;");
                }
            }
        }
    }

    void updatePreviewPanel(QListWidgetItem *current) {
        if (m_itemEditorOpen) return;
        updateSelectionIndicator();
        if (!current || !current->data(Qt::UserRole).isValid()) {
            m_previewStack->setCurrentIndex(0); return;
        }
        // Hapus animasi opacity — menyebabkan repaint ganda dan glitch visual
        m_previewStack->setGraphicsEffect(nullptr);
        int index = current->data(Qt::UserRole).toInt();
        const LauncherItem& it = m_data.items[index];
        m_previewIconLbl->setPixmap(IconHelper::getIcon(it.iconPath, it.type).pixmap(36, 36));
        m_previewTitleLbl->setText(it.name);
        m_previewTypeLbl->setText(it.type);
        m_previewValue->setPlainText(it.value);
        m_previewStack->setCurrentIndex(1);
    }

    void fadeOutAndQuit() {
        if (m_isClosing) return;
        m_isClosing = true;
        QPropertyAnimation *anim = new QPropertyAnimation(this, "windowOpacity");
        anim->setDuration(60); anim->setStartValue(this->windowOpacity()); anim->setEndValue(0.0);
        anim->setEasingCurve(QEasingCurve::Linear);
        connect(anim, &QPropertyAnimation::finished, qApp, &QApplication::quit);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

private slots:
    void handleItemExecution(QListWidgetItem *item = nullptr) {
        if (!item) item = m_listWidget->currentItem();
        if (!item || !item->data(Qt::UserRole).isValid()) return;
        const LauncherItem& selectedItem = m_data.items[item->data(Qt::UserRole).toInt()];

        if (selectedItem.type == "Snippet") {
            QApplication::clipboard()->setText(selectedItem.value); fadeOutAndQuit(); 
        } else if (selectedItem.type == "Bulk") {
            QStringList paths = selectedItem.value.split('\n', Qt::SkipEmptyParts);
            for (QString path : paths) {
                path = path.trimmed();
                if (path.isEmpty()) continue;
                if (path.startsWith("http://", Qt::CaseInsensitive) || path.startsWith("https://", Qt::CaseInsensitive)) QDesktopServices::openUrl(QUrl(path));
                else if (path.endsWith(".exe", Qt::CaseInsensitive)) QProcess::startDetached(path, QStringList());
                else QDesktopServices::openUrl(QUrl::fromLocalFile(path));
            }
            fadeOutAndQuit(); 
        } else if (selectedItem.type == "URL" || selectedItem.type == "File") {
            if (selectedItem.type == "URL") QDesktopServices::openUrl(QUrl(selectedItem.value)); 
            else QDesktopServices::openUrl(QUrl::fromLocalFile(selectedItem.value)); 
            fadeOutAndQuit(); 
        } else {
            if (!QProcess::startDetached(selectedItem.value, QStringList())) {
                g_blockAutoQuit = true;
                QMessageBox::critical(this, "Error", "Gagal menjalankan aplikasi lokal!");
                QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
            } else fadeOutAndQuit(); 
        }
    }

    void showContextMenu(const QPoint &pos) {
        QListWidgetItem *item = m_listWidget->itemAt(pos);
        if (!item) return;

        g_blockAutoQuit = true; 
        ColorTokens c = Theme::colors();
        QMenu contextMenu(this);
        contextMenu.setStyleSheet(QString(
            "QMenu { background-color: %1; border: 1px solid %2; border-radius: %3px; padding: 4px 0px; font-family: %4; font-size: %5; color: %6; letter-spacing: 0.3px; }"
            "QMenu::item { padding: 8px 16px; border-radius: 4px; margin: 2px 4px; }"
            "QMenu::item:selected { background-color: %7; color: %8; }"
        ).arg(c.bgSurface, c.borderSubtle).arg(Tokens::Rad_Lg).arg(FontTokens::Family, FontTokens::SizeMd, c.textPrimary, c.bgHover, c.textPrimary));

        QAction *editAction = contextMenu.addAction("Edit Shortcut");
        QAction *deleteAction = contextMenu.addAction("Hapus Shortcut"); 
        
        QAction *selectedAction = contextMenu.exec(m_listWidget->mapToGlobal(pos));
        int originalIndex = item->data(Qt::UserRole).toInt();
        if (selectedAction == editAction) {
            openItemEditor(originalIndex);
        } else if (selectedAction == deleteAction) {
            if (QMessageBox::question(this, "Konfirmasi", "Hapus shortcut ini?", QMessageBox::Yes|QMessageBox::No) == QMessageBox::Yes) {
                m_data.items.removeAt(originalIndex); StorageManager::saveData(m_jsonPath, m_data); refreshUI();
            }
        }
        QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
    }

    void showCatContextMenu(const QPoint& pos) {
        QListWidgetItem *item = m_catList->itemAt(pos);
        if (!item) return;

        // Jadikan section yang di-klik kanan sebagai section aktif
        m_catList->setCurrentItem(item);

        g_blockAutoQuit = true; 
        ColorTokens c = Theme::colors();
        QMenu contextMenu(this);
        contextMenu.setStyleSheet(QString(
            "QMenu { background-color: %1; border: 1px solid %2; border-radius: %3px; padding: 4px 0px; font-family: %4; font-size: %5; color: %6; letter-spacing: 0.3px; }"
            "QMenu::item { padding: 8px 16px; border-radius: 4px; margin: 2px 4px; }"
            "QMenu::item:selected { background-color: %7; color: %8; }"
            "QMenu::item:disabled { color: %9; }"
        ).arg(c.bgSurface, c.borderSubtle).arg(Tokens::Rad_Lg).arg(FontTokens::Family, FontTokens::SizeMd, c.textPrimary, c.bgHover, c.textPrimary, c.textTertiary));

        QAction *editAction = contextMenu.addAction("Edit Section Ini");
        QAction *deleteAction = contextMenu.addAction("Hapus Section Ini"); 
        deleteAction->setEnabled(!isDefaultCategory(m_currentCategory));
        
        QAction *selectedAction = contextMenu.exec(m_catList->mapToGlobal(pos));
        if (selectedAction == editAction) {
            editCategory();
        } else if (selectedAction == deleteAction) {
            deleteCurrentCategory();
        }
        QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
    }

    void addItem() {
        openItemEditor();
    }

    void addCategory() {
        g_blockAutoQuit = true; AddEditCategoryDialog dialog(this, "Tambah Section Baru");
        if (dialog.exec() == QDialog::Accepted) {
            QString newCat = dialog.getName();
            if (!newCat.isEmpty() && !m_data.categories.contains(newCat)) {
                m_data.categories.append(newCat); m_currentCategory = newCat; StorageManager::saveData(m_jsonPath, m_data); refreshCategories();
            }
        }
        QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
    }

    void editCategory() {
        QListWidgetItem *currentItem = m_catList->currentItem();
        if (!currentItem) return;
        QString oldName = currentItem->text();

        g_blockAutoQuit = true;
        AddEditCategoryDialog dialog(this, "Edit Nama Section", oldName);
        if (dialog.exec() == QDialog::Accepted) {
            QString newName = dialog.getName();
            if (!newName.isEmpty() && newName != oldName && !m_data.categories.contains(newName)) {
                int idx = m_data.categories.indexOf(oldName);
                if (idx != -1) {
                    m_data.categories[idx] = newName;
                    for (auto& i : m_data.items) {
                        if (i.category == oldName) i.category = newName;
                    }
                    m_currentCategory = newName;
                    StorageManager::saveData(m_jsonPath, m_data);
                    refreshCategories();
                }
            }
        }
        QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
    }

    // handleCategoryChanged dihapus — edit category kini pakai dialog, tidak perlu inline commit/cancel


    void deleteCurrentCategory() {
        if (isDefaultCategory(m_currentCategory)) return;

        g_blockAutoQuit = true;
        QDialog dialog(this);
        dialog.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        dialog.setAttribute(Qt::WA_TranslucentBackground);
        dialog.setFixedSize(340, 160);
        
        ColorTokens c = Theme::colors();
        QVBoxLayout *outerLayout = new QVBoxLayout(&dialog);
        outerLayout->setContentsMargins(10, 10, 10, 10);
        
        QFrame *bgFrame = new QFrame(&dialog);
        bgFrame->setStyleSheet(QString("QFrame { background-color: %1; border: 1px solid %2; border-radius: %3px; font-family: %4; }")
            .arg(c.bgCanvas, c.borderSubtle).arg(Tokens::Rad_Lg).arg(FontTokens::Family));
        
        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(bgFrame);
        shadow->setBlurRadius(20); shadow->setColor(QColor(0, 0, 0, 60)); shadow->setOffset(0, 4);
        bgFrame->setGraphicsEffect(shadow);

        QVBoxLayout *mainLayout = new QVBoxLayout(bgFrame);
        mainLayout->setContentsMargins(Tokens::Sp_Xl, Tokens::Sp_Xl, Tokens::Sp_Xl, Tokens::Sp_Xl);
        mainLayout->setSpacing(Tokens::Sp_Md);

        QLabel *titleLabel = new QLabel("Hapus Section?", bgFrame);
        titleLabel->setStyleSheet(QString("color: %1; font-size: %2; font-weight: bold; border: none;").arg(c.textPrimary, FontTokens::SizeLg));
        titleLabel->setAlignment(Qt::AlignCenter);
        mainLayout->addWidget(titleLabel);
        
        QLabel *descLabel = new QLabel("Hapus section ini beserta semua isinya?\nTindakan ini tidak dapat dibatalkan.", bgFrame);
        descLabel->setStyleSheet(QString("color: %1; font-size: %2; border: none;").arg(c.textSecondary, FontTokens::SizeSm));
        descLabel->setAlignment(Qt::AlignCenter);
        mainLayout->addWidget(descLabel);
        
        mainLayout->addStretch();
        
        QHBoxLayout *btnLayout = new QHBoxLayout();
        QPushButton *btnCancel = new QPushButton("Batal", bgFrame);
        QPushButton *btnHapus = new QPushButton("Hapus", bgFrame);
        
        btnCancel->setCursor(Qt::PointingHandCursor);
        btnCancel->setStyleSheet(QString("QPushButton { background-color: transparent; border: 1px solid %1; border-radius: %2px; padding: %3px; color: %4; font-size: %5; }")
            .arg(c.borderSubtle).arg(Tokens::Rad_Md).arg(Tokens::Sp_Md).arg(c.textPrimary, FontTokens::SizeMd, c.bgHover));
        
        btnHapus->setCursor(Qt::PointingHandCursor);
        btnHapus->setStyleSheet(QString("QPushButton { background-color: #FF4444; border: none; border-radius: %1px; padding: %2px; color: white; font-size: %3; font-weight: bold; }")
            .arg(Tokens::Rad_Md).arg(Tokens::Sp_Md).arg(FontTokens::SizeMd));
        
        btnLayout->addWidget(btnCancel);
        btnLayout->addWidget(btnHapus);
        mainLayout->addLayout(btnLayout);
        outerLayout->addWidget(bgFrame);

        connect(btnCancel, &QPushButton::clicked, &dialog, &QDialog::reject);
        connect(btnHapus, &QPushButton::clicked, &dialog, &QDialog::accept);

        if (dialog.exec() == QDialog::Accepted) {
            m_data.categories.removeAll(m_currentCategory);
            m_data.items.erase(std::remove_if(m_data.items.begin(), m_data.items.end(), [&](const LauncherItem& i){ return i.category == m_currentCategory; }), m_data.items.end());
            if (m_data.categories.isEmpty()) m_data.categories.append("Default");
            m_currentCategory = m_data.categories.first(); 
            StorageManager::saveData(m_jsonPath, m_data); 
            refreshCategories();
        }
        QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        // ── [1] WHEEL: redirect scroll vertikal ke horizontal di category bar ──────────
        if (watched == m_catList && event->type() == QEvent::Wheel) {
            QWheelEvent *we = static_cast<QWheelEvent*>(event);
            int delta = we->angleDelta().y();
            if (delta == 0) delta = we->angleDelta().x();
            QScrollBar *hBar = m_catList->horizontalScrollBar();
            if (hBar) hBar->setValue(hBar->value() - delta);
            return true;
        }


        // ── [2] LABEL "Tambah Item": klik teks label = klik tombol + ───────────────
        if (watched == m_addShortcutLabel && event->type() == QEvent::MouseButtonRelease) {
            addItem();
            return true;
        }

        // ── [2b] CATEGORY INLINE EDITOR dihapus — kini pakai dialog, tidak perlu intercept QLineEdit ──

        // ── [3] NAVIGASI GLOBAL: intercept semua key events via qApp-level filter ──────
        // Strategi: satu filter, logika jelas, tidak bergantung pada widget mana yang dapat fokus.
        if (event->type() == QEvent::KeyPress && QApplication::activeWindow() == this) {
            QKeyEvent *ke = static_cast<QKeyEvent*>(event);
            QWidget *fw = qApp->focusWidget();

            // Apakah user sedang mengetik di text field? (item editor / category editor)
            bool isTyping = fw && (qobject_cast<QLineEdit*>(fw) || qobject_cast<QTextEdit*>(fw));
            // Apakah sedang edit nama category? (untuk proteksi Escape)
            bool isCatEditing = fw && m_catList && m_catList->isAncestorOf(fw);

            // Escape: SELALU aktif
            //   - Jika item editor terbuka  → tutup editor
            //   - Jika sedang edit category → biarkan QLineEdit handler yang cancel
            //   - Selain itu               → tutup aplikasi
            if (ke->key() == Qt::Key_Escape) {
                if (m_itemEditorOpen) { closeItemEditor(); return true; }
                if (!isCatEditing)    { fadeOutAndQuit();  return true; }
                return false; // biarkan category editor menangani sendiri
            }

            // Navigasi: hanya aktif saat TIDAK sedang mengetik
            if (!isTyping) {
                switch (ke->key()) {
                    // Kiri/Kanan → ganti section (MUTLAK)
                    case Qt::Key_Left:  switchToCategory(-1); return true;
                    case Qt::Key_Right: switchToCategory(+1); return true;
                    // Atas/Bawah → navigasi item (MUTLAK)
                    case Qt::Key_Up:    navigateList(-1);     return true;
                    case Qt::Key_Down:  navigateList(+1);     return true;
                    // Enter → jalankan item yang dipilih
                    case Qt::Key_Return:
                    case Qt::Key_Enter:
                        if (!m_itemEditorOpen) { handleItemExecution(); return true; }
                        break;
                    default: break;
                }
            }
        }

        return QWidget::eventFilter(watched, event);
    }

    void showEvent(QShowEvent *event) override {
        QWidget::showEvent(event);
        QScreen *screen = QGuiApplication::primaryScreen();
        if (screen) {
            QRect screenGeom = screen->availableGeometry();
            this->move((screenGeom.width() - width()) / 2, screenGeom.height() / 4);
        }
        
        setWindowOpacity(1.0);
        this->activateWindow(); this->raise(); m_listWidget->setFocus(); 
    }

    void changeEvent(QEvent *event) override {
        if (event->type() == QEvent::ActivationChange) {
            QTimer::singleShot(150, this, [this]() {
                if (!isActiveWindow() && QApplication::activeWindow() == nullptr && !g_blockAutoQuit) fadeOutAndQuit(); 
            });
        }
        QWidget::changeEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) { m_dragging = true; m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft(); event->accept(); }
        QWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (m_dragging) { move(event->globalPosition().toPoint() - m_dragPosition); event->accept(); }
        QWidget::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) { m_dragging = false; event->accept(); }
        QWidget::mouseReleaseEvent(event);
    }

public:
    explicit MainWindow(QWidget *parent = nullptr) : QWidget(parent) {
        m_jsonPath = QCoreApplication::applicationDirPath() + "/data.json";
        m_data = StorageManager::loadData(m_jsonPath);
        if (!m_data.categories.isEmpty()) m_currentCategory = m_data.categories.first();

        setAttribute(Qt::WA_TranslucentBackground);
        setWindowFlags(Qt::FramelessWindowHint | Qt::Tool);
        
        QFont globalFont;
        globalFont.setFamilies(QStringList() << "Inter" << "Segoe UI" << "sans-serif");
        globalFont.setStyleHint(QFont::SansSerif); globalFont.setHintingPreference(QFont::PreferNoHinting);
        globalFont.setStyleStrategy(static_cast<QFont::StyleStrategy>(QFont::PreferAntialias | QFont::PreferQuality)); globalFont.setPointSize(10);
        QApplication::setFont(globalFont);

        ColorTokens c = Theme::colors();

        // Lebar 820px memberi setiap panel ~378px — cukup untuk editor pills (URL/Application/File/Bulk/Snippet)
        resize(820, 460);
        setStyleSheet(QString("QWidget { font-family: %1; }").arg(FontTokens::Family));

        QVBoxLayout *windowLayout = new QVBoxLayout(this);
        windowLayout->setContentsMargins(SHADOW_MARGIN, SHADOW_MARGIN, SHADOW_MARGIN, SHADOW_MARGIN);

        m_bgContainer = new QFrame(this);
        m_bgContainer->setObjectName("bgContainer");
        m_bgContainer->setStyleSheet(QString("QFrame#bgContainer { background-color: %1; border: 1px solid %2; border-radius: %3px; }")
            .arg(c.bgCanvas, c.borderSubtle).arg(Tokens::Rad_Lg)); 

        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(this);
        shadow->setBlurRadius(35); shadow->setColor(Theme::isDarkMode() ? QColor(0, 0, 0, 150) : QColor(0, 0, 0, 40));     
        shadow->setOffset(0, 10); m_bgContainer->setGraphicsEffect(shadow);    

        windowLayout->addWidget(m_bgContainer);

        QVBoxLayout *mainLayout = new QVBoxLayout(m_bgContainer);
        mainLayout->setContentsMargins(0, 0, 0, 0); mainLayout->setSpacing(0);

        // ================= HEADER: TABS PILL KATEGORI =================
        QFrame *headerFrame = new QFrame(m_bgContainer);
        headerFrame->setFixedHeight(52);
        headerFrame->setStyleSheet(QString("background: transparent; border-bottom: 1px solid %1;").arg(c.borderSubtle));
        
        QHBoxLayout *headerLayout = new QHBoxLayout(headerFrame);
        headerLayout->setContentsMargins(Tokens::Sp_Md, 0, Tokens::Sp_Lg, 0);

        m_catList = new QListWidget(headerFrame);
        m_catList->setFocusPolicy(Qt::NoFocus);
        m_catList->setFlow(QListView::LeftToRight);
        m_catList->setWrapping(false);
        m_catList->setFixedHeight(46);
        // Izinkan setiap pill punya lebar berbeda sesuai teks
        m_catList->setUniformItemSizes(false);
        m_catList->setResizeMode(QListView::Adjust);
        m_catList->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_catList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_catList->setStyleSheet(QString(
            "QListWidget { background: transparent; border: none; outline: none; }"
            "QListWidget::item { color: %1; padding: 6px 14px; margin-top: 5px; margin-bottom: 5px; margin-right: 4px; border-radius: 18px; font-weight: 500; font-size: 14px; letter-spacing: 0.3px; }"
            "QListWidget::item:hover { color: %2; }"
            "QListWidget::item:selected { color: %2; background-color: %3; font-weight: 600; }"
        ).arg(c.textSecondary, c.textPrimary, c.bgHover));

        headerLayout->addWidget(m_catList, 1);
        mainLayout->addWidget(headerFrame);

        // ================= BODY: KIRI (LIST) & KANAN (PREVIEW / EDITOR) =================
        QWidget *contentWidget = new QWidget(m_bgContainer);
        QHBoxLayout *contentLayout = new QHBoxLayout(contentWidget);
        contentLayout->setContentsMargins(0, 0, 0, 0); contentLayout->setSpacing(0); 

        m_listWidget = new QListWidget(contentWidget);
        m_listWidget->setFocusPolicy(Qt::StrongFocus);
        m_listWidget->setStyleSheet(QString(
            "QListWidget { background-color: transparent; border: none; outline: none; padding: %1px 0px; }"
            "QListWidget::item { border-radius: %2px; padding: 0px; margin: 6px %3px 6px %1px; border: none; }"
            "QListWidget::item:hover { background-color: #2E2E32; }" 
            "QListWidget::item:selected { background-color: %5; border: none; }"
        ).arg(Tokens::Sp_Sm).arg(Tokens::Rad_Md).arg(Tokens::Sp_Md).arg(c.bgSelected));

        m_listStack = new QStackedWidget(contentWidget);
        m_listStack->addWidget(m_listWidget);

        QWidget *emptyListWidget = new QWidget();
        QVBoxLayout *emptyListLayout = new QVBoxLayout(emptyListWidget);
        emptyListLayout->setAlignment(Qt::AlignCenter);
        emptyListLayout->setSpacing(Tokens::Sp_Sm);
        QLabel *emptyListIcon = new QLabel();
        emptyListIcon->setAlignment(Qt::AlignCenter);
        emptyListIcon->setPixmap(IconHelper::getIcon("", "Document").pixmap(36, 36));
        QLabel *emptyListText = new QLabel("Belum ada item\ndi section ini");
        emptyListText->setAlignment(Qt::AlignCenter);
        emptyListText->setWordWrap(true);
        emptyListText->setStyleSheet(QString("color: %1; font-size: %2; letter-spacing: 0.3px; border: none;").arg(c.textTertiary, FontTokens::SizeSm));
        emptyListLayout->addWidget(emptyListIcon);
        emptyListLayout->addWidget(emptyListText);
        m_listStack->addWidget(emptyListWidget);

        // Paksa panel kiri selalu dapat tepat 50% lebar — abaikan size hint konten
        m_listStack->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        m_listStack->setMinimumWidth(0);
        contentLayout->addWidget(m_listStack, 1);

        QFrame *vLine = new QFrame(contentWidget);
        vLine->setFrameShape(QFrame::VLine);
        vLine->setStyleSheet(QString("border: none; background: %1; min-width: 1px; max-width: 1px; margin: 0px;").arg(c.borderSubtle));
        contentLayout->addWidget(vLine);

        // KANAN: PANEL PREVIEW / STACK UTAMA
        m_previewStack = new QStackedWidget(contentWidget);
        m_previewStack->setStyleSheet(QString("background-color: transparent; border-top-right-radius: %1px; border-bottom-right-radius: %1px;").arg(Tokens::Rad_Lg));
        // Paksa panel kanan selalu dapat tepat 50% lebar — cegah editor page paksakan minimum width
        m_previewStack->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        m_previewStack->setMinimumWidth(0);
        
        QWidget *emptyPreviewWidget = new QWidget();
        QVBoxLayout *emptyPreviewLayout = new QVBoxLayout(emptyPreviewWidget);
        emptyPreviewLayout->setAlignment(Qt::AlignCenter);
        emptyPreviewLayout->setSpacing(Tokens::Sp_Sm);
        QLabel *emptyPreviewIcon = new QLabel();
        emptyPreviewIcon->setAlignment(Qt::AlignCenter);
        emptyPreviewIcon->setPixmap(IconHelper::getIcon("", "Snippet").pixmap(36, 36));
        QLabel *emptyPreviewText = new QLabel("Pilih item\nuntuk melihat detail");
        emptyPreviewText->setAlignment(Qt::AlignCenter);
        emptyPreviewText->setWordWrap(true);
        emptyPreviewText->setStyleSheet(QString("color: %1; font-size: %2; letter-spacing: 0.3px; border: none;").arg(c.textTertiary, FontTokens::SizeSm));
        emptyPreviewLayout->addWidget(emptyPreviewIcon);
        emptyPreviewLayout->addWidget(emptyPreviewText);
        m_previewStack->addWidget(emptyPreviewWidget);

        QFrame *detailFrame = new QFrame();
        detailFrame->setStyleSheet("QFrame { background-color: transparent; border: none; }");
        QVBoxLayout *detailLayout = new QVBoxLayout(detailFrame);
        detailLayout->setContentsMargins(Tokens::Sp_Xxl, Tokens::Sp_Xl, Tokens::Sp_Xxl, Tokens::Sp_Xxl);
        detailLayout->setSpacing(Tokens::Sp_Md);

        QHBoxLayout *previewHeaderLayout = new QHBoxLayout();
        previewHeaderLayout->setSpacing(Tokens::Sp_Md);

        m_previewIconLbl = new QLabel();
        m_previewIconLbl->setFixedSize(36, 36);

        QVBoxLayout *previewTitleCol = new QVBoxLayout();
        previewTitleCol->setSpacing(3);
        m_previewTitleLbl = new QLabel();
        m_previewTitleLbl->setStyleSheet(QString("font-weight: 600; color: %1; font-size: 15px; letter-spacing: 0.3px; border: none;").arg(c.textPrimary));
        m_previewTitleLbl->setWordWrap(true);
        m_previewTypeLbl = new QLabel();
        m_previewTypeLbl->setStyleSheet(QString("color: %1; font-size: 11px; font-weight: 500; letter-spacing: 0.3px; border: none;").arg(c.textTertiary));
        previewTitleCol->addWidget(m_previewTitleLbl);
        previewTitleCol->addWidget(m_previewTypeLbl);

        previewHeaderLayout->addWidget(m_previewIconLbl);
        previewHeaderLayout->addLayout(previewTitleCol, 1);
        detailLayout->addLayout(previewHeaderLayout);

        QFrame *hLine = new QFrame();
        hLine->setFrameShape(QFrame::HLine);
        hLine->setStyleSheet(QString("border: none; background: %1; min-height: 1px; max-height: 1px;").arg(c.borderSubtle));
        detailLayout->addWidget(hLine);

        m_previewValue = new QTextEdit();
        m_previewValue->setReadOnly(true);
        m_previewValue->setStyleSheet(QString("background-color: transparent; border: none; color: %1; font-size: %2; letter-spacing: 0.3px; line-height: 1.5;")
            .arg(c.textSecondary, FontTokens::SizeMd));
        detailLayout->addWidget(m_previewValue);
        m_previewStack->addWidget(detailFrame);

        // KANAN PAGE 2: EMBEDDED EDITOR (POLOS & FLAT)
        m_editorPage = new QWidget();
        QVBoxLayout *editorLayout = new QVBoxLayout(m_editorPage);
        editorLayout->setContentsMargins(Tokens::Sp_Xl, Tokens::Sp_Md, Tokens::Sp_Xl, Tokens::Sp_Md);
        editorLayout->setSpacing(Tokens::Sp_Sm);

        QString editorLabelStyle = QString("color: %1; font-size: %2; font-weight: 600; letter-spacing: 0.3px; border: none;").arg(c.textSecondary, FontTokens::SizeSm);
        QString editorInputStyle = QString("background-color: %1; border: 1px solid %2; border-radius: %3px; padding: %4px; color: %5; font-size: %6;")
            .arg(c.bgSurface, c.borderSubtle).arg(Tokens::Rad_Md).arg(Tokens::Sp_Sm).arg(c.textPrimary, FontTokens::SizeMd);
        QString editorBtnStyle = QString("background-color: %1; border: 1px solid %2; border-radius: %3px; padding: %4px %5px; color: %6; font-weight: bold; letter-spacing: 0.3px;")
            .arg(c.bgHover, c.borderSubtle).arg(Tokens::Rad_Md).arg(Tokens::Sp_Sm).arg(Tokens::Sp_Md).arg(c.textPrimary);

        m_editorNameInput = new QLineEdit(m_editorPage); 
        m_editorNameInput->setPlaceholderText("Masukkan Nama Shortcut...");
        m_editorNameInput->setStyleSheet(editorInputStyle);
        editorLayout->addWidget(m_editorNameInput);

        m_editorSelectedType = "URL";
        QHBoxLayout *editorPillLayout = new QHBoxLayout();
        editorPillLayout->setSpacing(6);
        editorPillLayout->setContentsMargins(0, 0, 0, 0);
        QStringList editorTypes = {"URL", "Application", "File", "Bulk", "Snippet"};
        for (const QString& type : editorTypes) {
            QString displayLabel = (type == "Snippet") ? "Text" : type;
            QPushButton *pill = new QPushButton(displayLabel, m_editorPage);
            pill->setProperty("typeKey", type);
            pill->setCursor(Qt::PointingHandCursor);
            pill->setCheckable(true);
            pill->setChecked(type == "URL");
            // setMinimumWidth(0): pastikan pill tidak paksa minimum width ke parent layout
            pill->setMinimumWidth(0);
            pill->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
            pill->setStyleSheet(QString(
                "QPushButton { background-color: %1; border: 1px solid %2; border-radius: 12px; padding: 4px 10px; color: %3; font-size: 9pt; font-weight: 500; letter-spacing: 0.3px; }"
                "QPushButton:hover { background-color: %4; }"
                "QPushButton:checked { background-color: %5; border-color: %5; color: %6; font-weight: 600; }"
            ).arg(c.bgSurface, c.borderSubtle, c.textSecondary, c.bgHover, c.accentBrand, c.textOnAccent));
            connect(pill, &QPushButton::clicked, this, [this, type]() { setEditorType(type); });
            m_editorTypeBtns.append(pill);
            editorPillLayout->addWidget(pill);
        }
        editorPillLayout->addStretch();
        editorLayout->addLayout(editorPillLayout);

        QLabel *editorValueLabel = new QLabel("Link URL / Path File / Teks Snippet:", m_editorPage); editorValueLabel->setStyleSheet(editorLabelStyle);
        editorLayout->addWidget(editorValueLabel);
        QHBoxLayout *editorValueLayout = new QHBoxLayout();
        editorValueLayout->setContentsMargins(0, 0, 0, 0);
        editorValueLayout->setSpacing(Tokens::Sp_Sm);
        m_editorValueInput = new QTextEdit(m_editorPage); m_editorValueInput->setStyleSheet(editorInputStyle); m_editorValueInput->setFixedHeight(64);
        QPushButton *editorBrowseValueBtn = new QPushButton("Pilih File...", m_editorPage);
        editorBrowseValueBtn->setStyleSheet(editorBtnStyle);
        editorValueLayout->addWidget(m_editorValueInput, 1);
        editorValueLayout->addWidget(editorBrowseValueBtn, 0);
        editorLayout->addLayout(editorValueLayout);

        QLabel *editorIconLabel = new QLabel("Ikon Gambar (Opsional):", m_editorPage); editorIconLabel->setStyleSheet(editorLabelStyle);
        editorLayout->addWidget(editorIconLabel);
        QHBoxLayout *editorIconLayout = new QHBoxLayout();
        editorIconLayout->setContentsMargins(0, 0, 0, 0);
        editorIconLayout->setSpacing(Tokens::Sp_Sm);
        m_editorIconInput = new QLineEdit(m_editorPage); m_editorIconInput->setStyleSheet(editorInputStyle);
        QPushButton *editorBrowseIconBtn = new QPushButton("Pilih...", m_editorPage);
        editorBrowseIconBtn->setStyleSheet(editorBtnStyle);
        editorIconLayout->addWidget(m_editorIconInput, 1);
        editorIconLayout->addWidget(editorBrowseIconBtn, 0);
        editorLayout->addLayout(editorIconLayout);

        QHBoxLayout *editorBtnLayout = new QHBoxLayout();
        editorBtnLayout->setContentsMargins(0, Tokens::Sp_Sm, 0, 0);
        QPushButton *editorCancelBtn = new QPushButton("Batal", m_editorPage);
        editorCancelBtn->setStyleSheet(QString("background-color: transparent; border: none; color: %1; font-weight: bold; padding: 10px 20px; letter-spacing: 0.3px;").arg(c.textSecondary));
        QPushButton *editorSaveBtn = new QPushButton("Simpan", m_editorPage);
        editorSaveBtn->setStyleSheet(QString("background-color: %1; color: %2; border: none; border-radius: %3px; padding: 10px 24px; font-weight: bold; letter-spacing: 0.3px;")
            .arg(c.accentBrand, c.textOnAccent).arg(Tokens::Rad_Md));
        editorSaveBtn->setDefault(true);
        editorBtnLayout->addStretch();
        editorBtnLayout->addWidget(editorCancelBtn);
        editorBtnLayout->addWidget(editorSaveBtn);
        editorLayout->addLayout(editorBtnLayout);

        m_previewStack->addWidget(m_editorPage);
        contentLayout->addWidget(m_previewStack, 1);

        // ================= FOOTER: NAVIGASI INSTUKSI =================
        QFrame *fLine = new QFrame(m_bgContainer);
        fLine->setFrameShape(QFrame::HLine);
        fLine->setStyleSheet(QString("border: none; background: %1; min-height: 1px; max-height: 1px;").arg(c.borderSubtle));

        QFrame *footerFrame = new QFrame(m_bgContainer);
        footerFrame->setFixedHeight(36);
        footerFrame->setStyleSheet("background: transparent;");

        QHBoxLayout *footerLayout = new QHBoxLayout(footerFrame);
        footerLayout->setContentsMargins(Tokens::Sp_Lg, 0, Tokens::Sp_Lg, 0);
        footerLayout->setSpacing(Tokens::Sp_Sm);

        m_settingsBtn = new QPushButton(footerFrame);
        QFont addBtnFont("Segoe UI Semibold");
        addBtnFont.setPixelSize(14);
        addBtnFont.setBold(true);
        m_settingsBtn->setFont(addBtnFont);
        m_settingsBtn->setText("+");
        m_settingsBtn->setFocusPolicy(Qt::NoFocus); m_settingsBtn->setCursor(Qt::PointingHandCursor); m_settingsBtn->setFixedSize(26, 26);
        m_settingsBtn->setStyleSheet(QString(
            "QPushButton { background-color: %1; border: none; border-radius: 13px; color: %2; }"
            "QPushButton:hover { background-color: %3; color: %4; }"
        ).arg(c.bgSelected, c.accentBrand, c.accentBrand, c.textOnAccent));

        m_addShortcutLabel = new QLabel("Tambah Item", footerFrame);
        m_addShortcutLabel->setCursor(Qt::PointingHandCursor);
        m_addShortcutLabel->setStyleSheet(QString("color: %1; font-size: 12px; font-weight: 600; letter-spacing: 0.3px;").arg(c.textPrimary));

        QLabel *footerText = new QLabel(footerFrame);
        footerText->setText("↑↓ Navigasi   ↵ Buka   ← → Ganti Section   Esc Tutup");
        footerText->setStyleSheet(QString("color: %1; font-size: 11px; font-weight: 500; letter-spacing: 0.3px;").arg(c.textTertiary));

        footerLayout->addWidget(m_settingsBtn);
        footerLayout->addWidget(m_addShortcutLabel);
        footerLayout->addStretch();
        footerLayout->addWidget(footerText);

        mainLayout->addWidget(contentWidget, 1);
        mainLayout->addWidget(fLine);
        mainLayout->addWidget(footerFrame);

        connect(editorBrowseValueBtn, &QPushButton::clicked, this, [this]() {
            g_blockAutoQuit = true;
            QString file = QFileDialog::getOpenFileName(this, "Pilih File", "", "Semua File (*.*)");
            if (!file.isEmpty()) {
                if (m_editorSelectedType == "Bulk") m_editorValueInput->setPlainText(m_editorValueInput->toPlainText() + "\n" + file);
                else m_editorValueInput->setPlainText(file);
            }
            QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
        });
        connect(editorBrowseIconBtn, &QPushButton::clicked, this, [this]() {
            g_blockAutoQuit = true;
            QString file = QFileDialog::getOpenFileName(this, "Pilih Ikon", "", "Gambar (*.png *.jpg *.jpeg *.ico)");
            if (!file.isEmpty()) m_editorIconInput->setText(file);
            QTimer::singleShot(200, []() { g_blockAutoQuit = false; });
        });
        connect(editorSaveBtn, &QPushButton::clicked, this, [this]() { saveItemEditor(); });
        connect(editorCancelBtn, &QPushButton::clicked, this, [this]() { closeItemEditor(); });

        // SIGNALS & SLOTS
        m_listWidget->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(m_listWidget, &QListWidget::customContextMenuRequested, this, &MainWindow::showContextMenu);
        connect(m_listWidget, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item){ handleItemExecution(item); });
        connect(m_listWidget, &QListWidget::itemSelectionChanged, this, [this](){ updatePreviewPanel(m_listWidget->currentItem()); });
        
        m_catList->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(m_catList, &QListWidget::customContextMenuRequested, this, &MainWindow::showCatContextMenu);
        connect(m_catList, &QListWidget::itemSelectionChanged, this, [this](){
            if(!m_catList->selectedItems().isEmpty()) {
                m_currentCategory = m_catList->selectedItems().first()->text(); refreshUI();
            }
        });
        // itemChanged dihapus — edit category kini pakai dialog, bukan inline editing

        connect(m_settingsBtn, &QPushButton::clicked, this, &MainWindow::addItem);

        // Satu event filter di level APLIKASI — mencakup semua key events
        // untuk semua widget tanpa perlu install satu per satu.
        // qApp filter berjalan sebelum event sampai ke widget manapun.
        qApp->installEventFilter(this);

        refreshCategories();
        QTimer::singleShot(1000, []() { g_blockAutoQuit = false; });
    }
};

/* =========================================================================
   6. MAIN ENTRY POINT
   ========================================================================= */
int main(int argc, char *argv[]) {
    #ifdef _WIN32
    FreeConsole();
    #endif

    #if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    #endif

    QApplication app(argc, argv);
    MainWindow window;  
    window.show();
    return app.exec();
}

#include "main.moc"