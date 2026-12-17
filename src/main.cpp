#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <random>
#include <cmath>

using namespace geode::prelude;

// Estado global de las opciones del mod
namespace GlassConfig {
    bool randomRotate = false;
    bool circularObjects = false;
    int circleCount = 12;      // Cantidad de objetos en el circulo
    float circleRadius = 90.f; // Radio en unidades del editor (30 = 1 bloque)
    bool isGenerating = false; // Evita bucle infinito al duplicar objetos
}

// Utilidad para dibujar un rectangulo con bordes redondeados y efecto cristal
static void drawGlassRect(
    CCDrawNode* draw,
    CCPoint origin,
    CCSize size,
    float radius,
    ccColor4F fillColor,
    float borderWidth,
    ccColor4F borderColor
) {
    int segments = 12;
    std::vector<CCPoint> verts;
    float x = origin.x;
    float y = origin.y;
    float w = size.width;
    float h = size.height;

    auto addCorner = [&](float cx, float cy, float startAngle) {
        for (int i = 0; i <= segments; ++i) {
            float angle = startAngle + (M_PI_2 * i) / segments;
            verts.push_back(ccp(cx + std::cos(angle) * radius, cy + std::sin(angle) * radius));
        }
    };

    addCorner(x + w - radius, y + h - radius, 0.f);
    addCorner(x + radius, y + h - radius, M_PI_2);
    addCorner(x + radius, y + radius, M_PI);
    addCorner(x + w - radius, y + radius, 3.f * M_PI_2);

    draw->drawPolygon(verts.data(), verts.size(), fillColor, borderWidth, borderColor);
}

// Menu flotante estilo Liquid Glass construido 100% a mano
class LiquidGlassMenu : public CCLayer {
protected:
    CCNode* m_panel = nullptr;
    CCDrawNode* m_rotToggleBg = nullptr;
    CCDrawNode* m_rotKnob = nullptr;
    CCDrawNode* m_circToggleBg = nullptr;
    CCDrawNode* m_circKnob = nullptr;
    CCLabelBMFont* m_countLabel = nullptr;
    CCLabelBMFont* m_radiusLabel = nullptr;

    void updateToggleVisuals() {
        // Toggle Random Rotate
        if (m_rotToggleBg && m_rotKnob) {
            m_rotToggleBg->clear();
            m_rotKnob->clear();
            ccColor4F bgCol = GlassConfig::randomRotate
                ? ccColor4F{0.18f, 0.78f, 1.0f, 0.55f}
                : ccColor4F{1.0f, 1.0f, 1.0f, 0.14f};
            ccColor4F borderCol = GlassConfig::randomRotate
                ? ccColor4F{0.55f, 0.92f, 1.0f, 0.90f}
                : ccColor4F{1.0f, 1.0f, 1.0f, 0.35f};

            drawGlassRect(m_rotToggleBg, ccp(0, 0), CCSize(46, 24), 12.f, bgCol, 1.2f, borderCol);
            float knobX = GlassConfig::randomRotate ? 34.f : 12.f;
            m_rotKnob->drawDot(ccp(knobX, 12.f), 8.5f, ccColor4F{1.f, 1.f, 1.f, 0.95f});
        }

        // Toggle Circular Objects
        if (m_circToggleBg && m_circKnob) {
            m_circToggleBg->clear();
            m_circKnob->clear();
            ccColor4F bgCol = GlassConfig::circularObjects
                ? ccColor4F{0.62f, 0.38f, 1.0f, 0.58f}
                : ccColor4F{1.0f, 1.0f, 1.0f, 0.14f};
            ccColor4F borderCol = GlassConfig::circularObjects
                ? ccColor4F{0.82f, 0.65f, 1.0f, 0.90f}
                : ccColor4F{1.0f, 1.0f, 1.0f, 0.35f};

            drawGlassRect(m_circToggleBg, ccp(0, 0), CCSize(46, 24), 12.f, bgCol, 1.2f, borderCol);
            float knobX = GlassConfig::circularObjects ? 34.f : 12.f;
            m_circKnob->drawDot(ccp(knobX, 12.f), 8.5f, ccColor4F{1.f, 1.f, 1.f, 0.95f});
        }

        if (m_countLabel) {
            m_countLabel->setString(fmt::format("{}", GlassConfig::circleCount).c_str());
        }
        if (m_radiusLabel) {
            m_radiusLabel->setString(fmt::format("{:.0f}", GlassConfig::circleRadius).c_str());
        }
    }

    CCMenuItemSpriteExtra* createGlassPillButton(const char* text, CCSize size, SEL_MenuHandler callback) {
        auto container = CCNode::create();
        container->setContentSize(size);

        auto bg = CCDrawNode::create();
        drawGlassRect(
            bg,
            ccp(0, 0),
            size,
            size.height * 0.45f,
            ccColor4F{1.f, 1.f, 1.f, 0.14f},
            1.f,
            ccColor4F{1.f, 1.f, 1.f, 0.45f}
        );
        container->addChild(bg);

        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.38f);
        lbl->setPosition(size / 2);
        container->addChild(lbl);

        return CCMenuItemSpriteExtra::create(container, this, callback);
    }

    void onToggleRandomRotate(CCObject*) {
        GlassConfig::randomRotate = !GlassConfig::randomRotate;
        updateToggleVisuals();
    }

    void onToggleCircular(CCObject*) {
        GlassConfig::circularObjects = !GlassConfig::circularObjects;
        updateToggleVisuals();
    }

    void onCountMinus(CCObject*) {
        if (GlassConfig::circleCount > 3) GlassConfig::circleCount--;
        updateToggleVisuals();
    }

    void onCountPlus(CCObject*) {
        if (GlassConfig::circleCount < 64) GlassConfig::circleCount++;
        updateToggleVisuals();
    }

    void onRadiusMinus(CCObject*) {
        if (GlassConfig::circleRadius > 30.f) GlassConfig::circleRadius -= 15.f;
        updateToggleVisuals();
    }

    void onRadiusPlus(CCObject*) {
        if (GlassConfig::circleRadius < 300.f) GlassConfig::circleRadius += 15.f;
        updateToggleVisuals();
    }

    void onClose(CCObject*) {
        if (m_panel) {
            m_panel->runAction(CCSequence::create(
                CCEaseBackIn::create(CCScaleTo::create(0.16f, 0.7f)),
                CCCallFunc::create(this, callfunc_selector(LiquidGlassMenu::removeSelf)),
                nullptr
            ));
        } else {
            this->removeFromParent();
        }
    }

    void removeSelf() {
        this->removeFromParent();
    }

public:
    bool init() override {
        if (!CCLayer::init()) return false;

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Fondo sutilmente oscurecido pero transparente para ver el nivel detras
        auto dim = CCLayerColor::create(ccc4(10, 14, 24, 95));
        this->addChild(dim);

        // Panel central estilo Liquid Glass
        CCSize panelSize(290.f, 225.f);
        m_panel = CCNode::create();
        m_panel->setContentSize(panelSize);
        m_panel->setAnchorPoint(ccp(0.5f, 0.5f));
        m_panel->setPosition(winSize / 2);
        this->addChild(m_panel, 2);

        // Sombra suave exterior
        auto shadow = CCDrawNode::create();
        drawGlassRect(
            shadow,
            ccp(-4.f, -6.f),
            CCSize(panelSize.width + 8.f, panelSize.height + 8.f),
            20.f,
            ccColor4F{0.f, 0.f, 0.f, 0.25f},
            0.f,
            ccColor4F{0.f, 0.f, 0.f, 0.f}
        );
        m_panel->addChild(shadow, -2);

        // Cuerpo principal traslucido (efecto cristal)
        auto glassBase = CCDrawNode::create();
        drawGlassRect(
            glassBase,
            ccp(0, 0),
            panelSize,
            18.f,
            ccColor4F{0.10f, 0.14f, 0.22f, 0.52f},
            1.6f,
            ccColor4F{1.0f, 1.0f, 1.0f, 0.55f}
        );
        m_panel->addChild(glassBase, -1);

        // Reflejo especular superior (efecto liquid glass)
        auto highlight = CCDrawNode::create();
        drawGlassRect(
            highlight,
            ccp(10.f, panelSize.height - 44.f),
            CCSize(panelSize.width - 20.f, 34.f),
            12.f,
            ccColor4F{1.0f, 1.0f, 1.0f, 0.11f},
            0.f,
            ccColor4F{1.f, 1.f, 1.f, 0.f}
        );
        m_panel->addChild(highlight, 0);

        // Titulo
        auto title = CCLabelBMFont::create("GlassEdit Tools", "bigFont.fnt");
        title->setScale(0.55f);
        title->setPosition(ccp(panelSize.width / 2, panelSize.height - 24.f));
        m_panel->addChild(title, 1);

        auto menu = CCMenu::create();
        menu->setPosition(ccp(0, 0));
        m_panel->addChild(menu, 2);

        // Boton cerrar (X de cristal)
        auto closeBtn = createGlassPillButton("X", CCSize(26, 26), menu_selector(LiquidGlassMenu::onClose));
        closeBtn->setPosition(ccp(panelSize.width - 22.f, panelSize.height - 22.f));
        menu->addChild(closeBtn);

        // --- OPCION 1: Random Rotate ---
        auto rotLabel = CCLabelBMFont::create("Random Rotate", "bigFont.fnt");
        rotLabel->setAnchorPoint(ccp(0, 0.5f));
        rotLabel->setScale(0.42f);
        rotLabel->setPosition(ccp(22.f, 148.f));
        m_panel->addChild(rotLabel, 1);

        auto rotBtnNode = CCNode::create();
        rotBtnNode->setContentSize(CCSize(46, 24));
        m_rotToggleBg = CCDrawNode::create();
        m_rotKnob = CCDrawNode::create();
        rotBtnNode->addChild(m_rotToggleBg);
        rotBtnNode->addChild(m_rotKnob);

        auto rotBtn = CCMenuItemSpriteExtra::create(
            rotBtnNode, this, menu_selector(LiquidGlassMenu::onToggleRandomRotate)
        );
        rotBtn->setPosition(ccp(panelSize.width - 45.f, 148.f));
        menu->addChild(rotBtn);

        // --- OPCION 2: Circular Objects ---
        auto circLabel = CCLabelBMFont::create("Circular Objects", "bigFont.fnt");
        circLabel->setAnchorPoint(ccp(0, 0.5f));
        circLabel->setScale(0.42f);
        circLabel->setPosition(ccp(22.f, 108.f));
        m_panel->addChild(circLabel, 1);

        auto circBtnNode = CCNode::create();
        circBtnNode->setContentSize(CCSize(46, 24));
        m_circToggleBg = CCDrawNode::create();
        m_circKnob = CCDrawNode::create();
        circBtnNode->addChild(m_circToggleBg);
        circBtnNode->addChild(m_circKnob);

        auto circBtn = CCMenuItemSpriteExtra::create(
            circBtnNode, this, menu_selector(LiquidGlassMenu::onToggleCircular)
        );
        circBtn->setPosition(ccp(panelSize.width - 45.f, 108.f));
        menu->addChild(circBtn);

        // --- Control: Cantidad de objetos ---
        auto cntTitle = CCLabelBMFont::create("Objects Count", "chatFont.fnt");
        cntTitle->setAnchorPoint(ccp(0, 0.5f));
        cntTitle->setScale(0.95f);
        cntTitle->setPosition(ccp(22.f, 68.f));
        m_panel->addChild(cntTitle, 1);

        auto cntMinus = createGlassPillButton("-", CCSize(24, 22), menu_selector(LiquidGlassMenu::onCountMinus));
        cntMinus->setPosition(ccp(panelSize.width - 82.f, 68.f));
        menu->addChild(cntMinus);

        m_countLabel = CCLabelBMFont::create("12", "bigFont.fnt");
        m_countLabel->setScale(0.38f);
        m_countLabel->setPosition(ccp(panelSize.width - 54.f, 68.f));
        m_panel->addChild(m_countLabel, 1);

        auto cntPlus = createGlassPillButton("+", CCSize(24, 22), menu_selector(LiquidGlassMenu::onCountPlus));
        cntPlus->setPosition(ccp(panelSize.width - 26.f, 68.f));
        menu->addChild(cntPlus);

        // --- Control: Radio del circulo ---
        auto radTitle = CCLabelBMFont::create("Circle Radius", "chatFont.fnt");
        radTitle->setAnchorPoint(ccp(0, 0.5f));
        radTitle->setScale(0.95f);
        radTitle->setPosition(ccp(22.f, 34.f));
        m_panel->addChild(radTitle, 1);

        auto radMinus = createGlassPillButton("-", CCSize(24, 22), menu_selector(LiquidGlassMenu::onRadiusMinus));
        radMinus->setPosition(ccp(panelSize.width - 82.f, 34.f));
        menu->addChild(radMinus);

        m_radiusLabel = CCLabelBMFont::create("90", "bigFont.fnt");
        m_radiusLabel->setScale(0.38f);
        m_radiusLabel->setPosition(ccp(panelSize.width - 54.f, 34.f));
        m_panel->addChild(m_radiusLabel, 1);

        auto radPlus = createGlassPillButton("+", CCSize(24, 22), menu_selector(LiquidGlassMenu::onRadiusPlus));
        radPlus->setPosition(ccp(panelSize.width - 26.f, 34.f));
        menu->addChild(radPlus);

        updateToggleVisuals();

        // Animacion de entrada elastica
        m_panel->setScale(0.75f);
        m_panel->runAction(CCEaseBackOut::create(CCScaleTo::create(0.22f, 1.0f)));

        return true;
    }

    static LiquidGlassMenu* create() {
        auto ret = new LiquidGlassMenu();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Hook al EditorUI para agregar el boton de cristal
class $modify(GlassEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Boton personalizado de cristal en la parte superior izquierda
        auto btnNode = CCNode::create();
        CCSize btnSize(40.f, 40.f);
        btnNode->setContentSize(btnSize);

        auto bg = CCDrawNode::create();
        drawGlassRect(
            bg,
            ccp(0, 0),
            btnSize,
            12.f,
            ccColor4F{0.12f, 0.18f, 0.28f, 0.55f},
            1.4f,
            ccColor4F{0.75f, 0.92f, 1.0f, 0.78f}
        );
        btnNode->addChild(bg);

        auto lbl = CCLabelBMFont::create("GE", "bigFont.fnt");
        lbl->setScale(0.45f);
        lbl->setPosition(btnSize / 2);
        btnNode->addChild(lbl);

        auto glassBtn = CCMenuItemSpriteExtra::create(
            btnNode, this, menu_selector(GlassEditorUI::onOpenGlassMenu)
        );
        glassBtn->setPosition(ccp(winSize.width / 2 - 190.f, winSize.height / 2 - 26.f));

        auto menu = CCMenu::create();
        menu->setPosition(winSize / 2);
        menu->addChild(glassBtn);
        menu->setID("glass-edit-menu"_spr);
        this->addChild(menu, 100);

        return true;
    }

    void onOpenGlassMenu(CCObject*) {
        if (this->getChildByID("liquid-glass-popup"_spr)) return;
        auto popup = LiquidGlassMenu::create();
        popup->setID("liquid-glass-popup"_spr);
        this->addChild(popup, 1000);
    }

    GameObject* createObject(int objectID, CCPoint position) {
        auto obj = EditorUI::createObject(objectID, position);
        if (!obj || GlassConfig::isGenerating) return obj;

        // 1. Random Rotate
        if (GlassConfig::randomRotate) {
            static std::mt19937 rng(std::random_device{}());
            std::uniform_real_distribution<float> dist(0.f, 360.f);
            obj->setRotation(dist(rng));
        }

        // 2. Circular Objects
        if (GlassConfig::circularObjects && GlassConfig::circleCount >= 3) {
            GlassConfig::isGenerating = true;
            float baseAngle = 360.f / GlassConfig::circleCount;
            float radius = GlassConfig::circleRadius;

            // Posiciona el primer objeto en el angulo 0
            obj->setPosition(ccp(position.x + radius, position.y));
            obj->setRotation(0.f);

            // Crea el resto de objetos alrededor del centro
            for (int i = 1; i < GlassConfig::circleCount; ++i) {
                float angleDeg = baseAngle * i;
                float angleRad = angleDeg * (M_PI / 180.f);
                CCPoint newPos = ccp(
                    position.x + std::cos(angleRad) * radius,
                    position.y + std::sin(angleRad) * radius
                );
                auto clone = EditorUI::createObject(objectID, newPos);
                if (clone) {
                    clone->setRotation(-angleDeg);
                }
            }
            GlassConfig::isGenerating = false;
        }

        return obj;
    }
};
