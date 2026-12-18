#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <random>
#include <cmath>
#include <vector>
#include <string>

using namespace geode::prelude;

namespace GlassState {
    bool randomRotate = false;
    bool circularObjects = false;
    int circleCount = 12;
    float circleRadius = 90.f;
    bool isSpawningCircle = false;

    // Historial de cambios y acciones del mod (se actualiza cada vez que hacemos cambios o usas funciones)
    std::vector<std::string> changelogEntries = {
        "[v1.1.0] Boton reducido a 28x28 y mejor posicionado.",
        "[v1.1.0] UI Liquid Glass mas limpia con pestanas.",
        "[v1.1.0] Agregado menu Changelog en vivo.",
        "[v1.1.0] Corregido bug de bucle en Circular Objects.",
        "[v1.0.0] Random Rotate y Circular Objects iniciales."
    };

    void addLog(const std::string& entry) {
        changelogEntries.insert(changelogEntries.begin(), entry);
        if (changelogEntries.size() > 14) {
            changelogEntries.pop_back();
        }
    }
}

// Dibuja capsula/panel estilo Liquid Glass con borde refractivo y brillo curvo
static void drawLiquidBubble(
    CCDrawNode* draw,
    CCPoint origin,
    CCSize size,
    float radius,
    ccColor4F fill,
    ccColor4F rimLight,
    bool withGloss = true
) {
    if (!draw) return;
    draw->clear();

    const int segs = 14;
    const float maxR = std::min({radius, size.width * 0.5f, size.height * 0.5f});
    std::vector<CCPoint> poly;
    poly.reserve((segs + 1) * 4);

    float x0 = origin.x;
    float y0 = origin.y;
    float x1 = origin.x + size.width;
    float y1 = origin.y + size.height;

    auto pushArc = [&](float cx, float cy, float a0, float a1) {
        for (int i = 0; i <= segs; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(segs);
            float ang = a0 + (a1 - a0) * t;
            poly.push_back(ccp(cx + std::cos(ang) * maxR, cy + std::sin(ang) * maxR));
        }
    };

    pushArc(x1 - maxR, y1 - maxR, 0.f, static_cast<float>(M_PI_2));
    pushArc(x0 + maxR, y1 - maxR, static_cast<float>(M_PI_2), static_cast<float>(M_PI));
    pushArc(x0 + maxR, y0 + maxR, static_cast<float>(M_PI), static_cast<float>(3.0 * M_PI_2));
    pushArc(x1 - maxR, y0 + maxR, static_cast<float>(3.0 * M_PI_2), static_cast<float>(2.0 * M_PI));

    draw->drawPolygon(poly.data(), poly.size(), fill, 1.3f, rimLight);

    if (withGloss && size.height > 18.f && size.width > 24.f) {
        // Reflejo superior tipo burbuja de cristal
        float gx = x0 + maxR * 0.6f;
        float gy = y1 - std::max(7.f, size.height * 0.22f);
        float gw = std::max(10.f, size.width - maxR * 1.2f);
        float gh = std::min(10.f, size.height * 0.16f);
        ccColor4F glossCol{1.f, 1.f, 1.f, 0.16f};
        CCPoint glossPoly[4] = {
            ccp(gx, gy),
            ccp(gx + gw, gy),
            ccp(gx + gw - 3.f, gy + gh),
            ccp(gx + 3.f, gy + gh)
        };
        draw->drawPolygon(glossPoly, 4, glossCol, 0.f, glossCol);
    }
}

class GlassEditorPopup : public CCLayer {
protected:
    CCNode* m_card = nullptr;
    CCNode* m_toolsTabContent = nullptr;
    CCNode* m_logTabContent = nullptr;

    CCDrawNode* m_tabToolsBg = nullptr;
    CCDrawNode* m_tabLogBg = nullptr;

    CCDrawNode* m_rotTrack = nullptr;
    CCDrawNode* m_rotThumb = nullptr;

    CCDrawNode* m_circTrack = nullptr;
    CCDrawNode* m_circThumb = nullptr;

    CCLabelBMFont* m_countVal = nullptr;
    CCLabelBMFont* m_radiusVal = nullptr;

    int m_activeTab = 0; // 0 = Tools, 1 = Changelog

    void refreshUI() {
        bool isTools = (m_activeTab == 0);
        if (m_toolsTabContent) m_toolsTabContent->setVisible(isTools);
        if (m_logTabContent) m_logTabContent->setVisible(!isTools);

        // Estilo de pestanas tipo cristal
        drawLiquidBubble(
            m_tabToolsBg,
            ccp(0, 0),
            CCSize(116.f, 22.f),
            11.f,
            isTools ? ccColor4F{0.22f, 0.72f, 1.0f, 0.42f} : ccColor4F{1.f, 1.f, 1.f, 0.08f},
            isTools ? ccColor4F{0.75f, 0.95f, 1.f, 0.85f} : ccColor4F{1.f, 1.f, 1.f, 0.28f},
            false
        );

        drawLiquidBubble(
            m_tabLogBg,
            ccp(0, 0),
            CCSize(116.f, 22.f),
            11.f,
            !isTools ? ccColor4F{0.62f, 0.45f, 1.0f, 0.42f} : ccColor4F{1.f, 1.f, 1.f, 0.08f},
            !isTools ? ccColor4F{0.85f, 0.72f, 1.f, 0.85f} : ccColor4F{1.f, 1.f, 1.f, 0.28f},
            false
        );

        // Switch Random Rotate
        drawLiquidBubble(
            m_rotTrack,
            ccp(0, 0),
            CCSize(42.f, 20.f),
            10.f,
            GlassState::randomRotate ? ccColor4F{0.15f, 0.78f, 1.0f, 0.50f} : ccColor4F{1.f, 1.f, 1.f, 0.12f},
            GlassState::randomRotate ? ccColor4F{0.65f, 0.94f, 1.f, 0.90f} : ccColor4F{1.f, 1.f, 1.f, 0.35f},
            false
        );
        if (m_rotThumb) {
            m_rotThumb->clear();
            float tx = GlassState::randomRotate ? 32.f : 10.f;
            m_rotThumb->drawDot(ccp(tx, 10.f), 7.f, ccColor4F{1.f, 1.f, 1.f, 0.95f});
        }

        // Switch Circular Objects
        drawLiquidBubble(
            m_circTrack,
            ccp(0, 0),
            CCSize(42.f, 20.f),
            10.f,
            GlassState::circularObjects ? ccColor4F{0.62f, 0.38f, 1.0f, 0.52f} : ccColor4F{1.f, 1.f, 1.f, 0.12f},
            GlassState::circularObjects ? ccColor4F{0.85f, 0.70f, 1.f, 0.90f} : ccColor4F{1.f, 1.f, 1.f, 0.35f},
            false
        );
        if (m_circThumb) {
            m_circThumb->clear();
            float tx = GlassState::circularObjects ? 32.f : 10.f;
            m_circThumb->drawDot(ccp(tx, 10.f), 7.f, ccColor4F{1.f, 1.f, 1.f, 0.95f});
        }

        if (m_countVal) {
            m_countVal->setString(fmt::format("{}", GlassState::circleCount).c_str());
        }
        if (m_radiusVal) {
            m_radiusVal->setString(fmt::format("{:.0f}", GlassState::circleRadius).c_str());
        }

        rebuildChangelogList();
    }

    void rebuildChangelogList() {
        if (!m_logTabContent) return;
        m_logTabContent->removeAllChildren();

        float startY = 82.f;
        int maxLines = std::min<int>(6, static_cast<int>(GlassState::changelogEntries.size()));
        for (int i = 0; i < maxLines; ++i) {
            auto line = CCLabelBMFont::create(GlassState::changelogEntries[i].c_str(), "chatFont.fnt");
            line->setAnchorPoint(ccp(0.f, 0.5f));
            line->setScale(0.76f);
            line->setPosition(ccp(18.f, startY - i * 15.f));
            if (i == 0) {
                line->setColor(ccc3(150, 235, 255));
            }
            m_logTabContent->addChild(line);
        }
    }

    CCMenuItemSpriteExtra* makePillBtn(const char* label, CCSize sz, SEL_MenuHandler cb) {
        auto box = CCNode::create();
        box->setContentSize(sz);

        auto bg = CCDrawNode::create();
        drawLiquidBubble(
            bg,
            ccp(0, 0),
            sz,
            sz.height * 0.45f,
            ccColor4F{1.f, 1.f, 1.f, 0.12f},
            ccColor4F{1.f, 1.f, 1.f, 0.45f},
            false
        );
        box->addChild(bg);

        auto txt = CCLabelBMFont::create(label, "bigFont.fnt");
        txt->setScale(0.32f);
        txt->setPosition(sz / 2);
        box->addChild(txt);

        return CCMenuItemSpriteExtra::create(box, this, cb);
    }

    void onTabTools(CCObject*) {
        m_activeTab = 0;
        refreshUI();
    }

    void onTabLog(CCObject*) {
        m_activeTab = 1;
        refreshUI();
    }

    void onToggleRandom(CCObject*) {
        GlassState::randomRotate = !GlassState::randomRotate;
        GlassState::addLog(
            std::string("[Live] Random Rotate: ") + (GlassState::randomRotate ? "ON" : "OFF")
        );
        refreshUI();
    }

    void onToggleCircular(CCObject*) {
        GlassState::circularObjects = !GlassState::circularObjects;
        GlassState::addLog(
            std::string("[Live] Circular Objects: ") + (GlassState::circularObjects ? "ON" : "OFF")
        );
        refreshUI();
    }

    void onDecCount(CCObject*) {
        if (GlassState::circleCount > 3) {
            GlassState::circleCount--;
            GlassState::addLog(fmt::format("[Live] Count: {}", GlassState::circleCount));
            refreshUI();
        }
    }

    void onIncCount(CCObject*) {
        if (GlassState::circleCount < 48) {
            GlassState::circleCount++;
            GlassState::addLog(fmt::format("[Live] Count: {}", GlassState::circleCount));
            refreshUI();
        }
    }

    void onDecRadius(CCObject*) {
        if (GlassState::circleRadius > 30.f) {
            GlassState::circleRadius -= 15.f;
            GlassState::addLog(fmt::format("[Live] Radius: {:.0f}", GlassState::circleRadius));
            refreshUI();
        }
    }

    void onIncRadius(CCObject*) {
        if (GlassState::circleRadius < 240.f) {
            GlassState::circleRadius += 15.f;
            GlassState::addLog(fmt::format("[Live] Radius: {:.0f}", GlassState::circleRadius));
            refreshUI();
        }
    }

    void onClose(CCObject*) {
        if (m_card) {
            m_card->runAction(CCSequence::create(
                CCEaseBackIn::create(CCScaleTo::create(0.14f, 0.75f)),
                CCCallFunc::create(this, callfunc_selector(GlassEditorPopup::closeImmediate)),
                nullptr
            ));
        } else {
            closeImmediate();
        }
    }

    void closeImmediate() {
        this->removeFromParent();
    }

public:
    bool init() override {
        if (!CCLayer::init()) return false;

        this->setTouchEnabled(true);
        auto win = CCDirector::sharedDirector()->getWinSize();

        // Fondo muy suave para mantener el nivel visible detras
        auto backdrop = CCLayerColor::create(ccc4(8, 12, 20, 75));
        this->addChild(backdrop);

        CCSize cardSize(268.f, 186.f);
        m_card = CCNode::create();
        m_card->setContentSize(cardSize);
        m_card->setAnchorPoint(ccp(0.5f, 0.5f));
        m_card->setPosition(win / 2);
        this->addChild(m_card, 2);

        // Cristal principal
        auto body = CCDrawNode::create();
        drawLiquidBubble(
            body,
            ccp(0, 0),
            cardSize,
            18.f,
            ccColor4F{0.10f, 0.14f, 0.22f, 0.56f},
            ccColor4F{0.85f, 0.95f, 1.0f, 0.65f},
            true
        );
        m_card->addChild(body, -1);

        // Encabezado compacto
        auto header = CCLabelBMFont::create("GlassEdit", "bigFont.fnt");
        header->setScale(0.45f);
        header->setPosition(ccp(62.f, cardSize.height - 18.f));
        m_card->addChild(header);

        auto menu = CCMenu::create();
        menu->setPosition(ccp(0, 0));
        m_card->addChild(menu, 5);

        // Cerrar
        auto closeBtn = makePillBtn("X", CCSize(22.f, 22.f), menu_selector(GlassEditorPopup::onClose));
        closeBtn->setPosition(ccp(cardSize.width - 18.f, cardSize.height - 18.f));
        menu->addChild(closeBtn);

        // Pestanas: Tools / Changelog
        auto tabToolsNode = CCNode::create();
        tabToolsNode->setContentSize(CCSize(116.f, 22.f));
        m_tabToolsBg = CCDrawNode::create();
        tabToolsNode->addChild(m_tabToolsBg);
        auto tabToolsLbl = CCLabelBMFont::create("Tools", "bigFont.fnt");
        tabToolsLbl->setScale(0.30f);
        tabToolsLbl->setPosition(ccp(58.f, 11.f));
        tabToolsNode->addChild(tabToolsLbl);

        auto tabToolsBtn = CCMenuItemSpriteExtra::create(
            tabToolsNode, this, menu_selector(GlassEditorPopup::onTabTools)
        );
        tabToolsBtn->setPosition(ccp(74.f, cardSize.height - 42.f));
        menu->addChild(tabToolsBtn);

        auto tabLogNode = CCNode::create();
        tabLogNode->setContentSize(CCSize(116.f, 22.f));
        m_tabLogBg = CCDrawNode::create();
        tabLogNode->addChild(m_tabLogBg);
        auto tabLogLbl = CCLabelBMFont::create("Changelog", "bigFont.fnt");
        tabLogLbl->setScale(0.30f);
        tabLogLbl->setPosition(ccp(58.f, 11.f));
        tabLogNode->addChild(tabLogLbl);

        auto tabLogBtn = CCMenuItemSpriteExtra::create(
            tabLogNode, this, menu_selector(GlassEditorPopup::onTabLog)
        );
        tabLogBtn->setPosition(ccp(194.f, cardSize.height - 42.f));
        menu->addChild(tabLogBtn);

        // --- CONTENIDO PESTAÑA TOOLS ---
        m_toolsTabContent = CCNode::create();
        m_toolsTabContent->setContentSize(cardSize);
        m_card->addChild(m_toolsTabContent, 2);

        auto toolsMenu = CCMenu::create();
        toolsMenu->setPosition(ccp(0, 0));
        m_toolsTabContent->addChild(toolsMenu, 3);

        // Random Rotate
        auto rotLbl = CCLabelBMFont::create("Random Rotate", "bigFont.fnt");
        rotLbl->setAnchorPoint(ccp(0.f, 0.5f));
        rotLbl->setScale(0.36f);
        rotLbl->setPosition(ccp(18.f, 114.f));
        m_toolsTabContent->addChild(rotLbl);

        auto rotSwitch = CCNode::create();
        rotSwitch->setContentSize(CCSize(42.f, 20.f));
        m_rotTrack = CCDrawNode::create();
        m_rotThumb = CCDrawNode::create();
        rotSwitch->addChild(m_rotTrack);
        rotSwitch->addChild(m_rotThumb);
        auto rotItem = CCMenuItemSpriteExtra::create(
            rotSwitch, this, menu_selector(GlassEditorPopup::onToggleRandom)
        );
        rotItem->setPosition(ccp(cardSize.width - 38.f, 114.f));
        toolsMenu->addChild(rotItem);

        // Circular Objects
        auto circLbl = CCLabelBMFont::create("Circular Objects", "bigFont.fnt");
        circLbl->setAnchorPoint(ccp(0.f, 0.5f));
        circLbl->setScale(0.36f);
        circLbl->setPosition(ccp(18.f, 84.f));
        m_toolsTabContent->addChild(circLbl);

        auto circSwitch = CCNode::create();
        circSwitch->setContentSize(CCSize(42.f, 20.f));
        m_circTrack = CCDrawNode::create();
        m_circThumb = CCDrawNode::create();
        circSwitch->addChild(m_circTrack);
        circSwitch->addChild(m_circThumb);
        auto circItem = CCMenuItemSpriteExtra::create(
            circSwitch, this, menu_selector(GlassEditorPopup::onToggleCircular)
        );
        circItem->setPosition(ccp(cardSize.width - 38.f, 84.f));
        toolsMenu->addChild(circItem);

        // Count
        auto cntLbl = CCLabelBMFont::create("Count", "chatFont.fnt");
        cntLbl->setAnchorPoint(ccp(0.f, 0.5f));
        cntLbl->setScale(0.90f);
        cntLbl->setPosition(ccp(18.f, 54.f));
        m_toolsTabContent->addChild(cntLbl);

        auto cMinus = makePillBtn("-", CCSize(20.f, 20.f), menu_selector(GlassEditorPopup::onDecCount));
        cMinus->setPosition(ccp(cardSize.width - 74.f, 54.f));
        toolsMenu->addChild(cMinus);

        m_countVal = CCLabelBMFont::create("12", "bigFont.fnt");
        m_countVal->setScale(0.32f);
        m_countVal->setPosition(ccp(cardSize.width - 48.f, 54.f));
        m_toolsTabContent->addChild(m_countVal);

        auto cPlus = makePillBtn("+", CCSize(20.f, 20.f), menu_selector(GlassEditorPopup::onIncCount));
        cPlus->setPosition(ccp(cardSize.width - 22.f, 54.f));
        toolsMenu->addChild(cPlus);

        // Radius
        auto radLbl = CCLabelBMFont::create("Radius", "chatFont.fnt");
        radLbl->setAnchorPoint(ccp(0.f, 0.5f));
        radLbl->setScale(0.90f);
        radLbl->setPosition(ccp(18.f, 26.f));
        m_toolsTabContent->addChild(radLbl);

        auto rMinus = makePillBtn("-", CCSize(20.f, 20.f), menu_selector(GlassEditorPopup::onDecRadius));
        rMinus->setPosition(ccp(cardSize.width - 74.f, 26.f));
        toolsMenu->addChild(rMinus);

        m_radiusVal = CCLabelBMFont::create("90", "bigFont.fnt");
        m_radiusVal->setScale(0.32f);
        m_radiusVal->setPosition(ccp(cardSize.width - 48.f, 26.f));
        m_toolsTabContent->addChild(m_radiusVal);

        auto rPlus = makePillBtn("+", CCSize(20.f, 20.f), menu_selector(GlassEditorPopup::onIncRadius));
        rPlus->setPosition(ccp(cardSize.width - 22.f, 26.f));
        toolsMenu->addChild(rPlus);

        // --- CONTENIDO PESTAÑA CHANGELOG ---
        m_logTabContent = CCNode::create();
        m_logTabContent->setContentSize(cardSize);
        m_card->addChild(m_logTabContent, 2);

        refreshUI();

        m_card->setScale(0.8f);
        m_card->runAction(CCEaseBackOut::create(CCScaleTo::create(0.18f, 1.0f)));
        return true;
    }

    static GlassEditorPopup* create() {
        auto ret = new GlassEditorPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Guard seguro para evitar reentradas en createObject
struct CircleGuard {
    bool active = false;
    explicit CircleGuard(bool cond) {
        if (cond && !GlassState::isSpawningCircle) {
            GlassState::isSpawningCircle = true;
            active = true;
        }
    }
    ~CircleGuard() {
        if (active) {
            GlassState::isSpawningCircle = false;
        }
    }
};

class $modify(GlassEditorHook, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // Boton pequeno (28x28) estilo burbuja de cristal
        CCSize miniSize(28.f, 28.f);
        auto miniBox = CCNode::create();
        miniBox->setContentSize(miniSize);

        auto miniBg = CCDrawNode::create();
        drawLiquidBubble(
            miniBg,
            ccp(0, 0),
            miniSize,
            9.f,
            ccColor4F{0.12f, 0.18f, 0.28f, 0.55f},
            ccColor4F{0.80f, 0.94f, 1.0f, 0.82f},
            true
        );
        miniBox->addChild(miniBg);

        auto miniTxt = CCLabelBMFont::create("GE", "bigFont.fnt");
        miniTxt->setScale(0.32f);
        miniTxt->setPosition(miniSize / 2);
        miniBox->addChild(miniTxt);

        auto miniBtn = CCMenuItemSpriteExtra::create(
            miniBox, this, menu_selector(GlassEditorHook::onOpenGlassPanel)
        );
        // Posicion discreta arriba a la izquierda sin tapar controles principales
        miniBtn->setPosition(ccp(-win.width / 2 + 26.f, win.height / 2 - 54.f));

        auto hostMenu = CCMenu::create();
        hostMenu->setPosition(win / 2);
        hostMenu->addChild(miniBtn);
        hostMenu->setID("glassedit-mini-menu"_spr);
        this->addChild(hostMenu, 120);

        return true;
    }

    void onOpenGlassPanel(CCObject*) {
        if (this->getChildByID("glassedit-popup"_spr)) return;
        auto popup = GlassEditorPopup::create();
        popup->setID("glassedit-popup"_spr);
        this->addChild(popup, 1000);
    }

    GameObject* createObject(int objectID, CCPoint position) {
        if (GlassState::isSpawningCircle) {
            return EditorUI::createObject(objectID, position);
        }

        auto obj = EditorUI::createObject(objectID, position);
        if (!obj) return nullptr;

        if (GlassState::randomRotate) {
            static std::mt19937 rng(std::random_device{}());
            std::uniform_real_distribution<float> dist(0.f, 360.f);
            obj->setRotation(dist(rng));
        }

        if (GlassState::circularObjects && GlassState::circleCount >= 3) {
            CircleGuard guard(true);
            if (guard.active) {
                int count = GlassState::circleCount;
                float radius = GlassState::circleRadius;
                float stepDeg = 360.f / static_cast<float>(count);

                // Coloca el primer objeto en el borde superior/derecho del circulo
                obj->setPosition(ccp(position.x + radius, position.y));
                obj->setRotation(0.f);

                for (int i = 1; i < count; ++i) {
                    float deg = stepDeg * static_cast<float>(i);
                    float rad = deg * static_cast<float>(M_PI / 180.0);
                    CCPoint pt = ccp(
                        position.x + std::cos(rad) * radius,
                        position.y + std::sin(rad) * radius
                    );
                    auto clone = EditorUI::createObject(objectID, pt);
                    if (clone) {
                        clone->setRotation(-deg);
                    }
                }
            }
        }

        return obj;
    }
};
