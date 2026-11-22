#pragma once

#include <mishmesh/core/SettingsPanel.h>
#include <mishmesh/widgets/QrView.h>

namespace mishmesh {

class Canvas;

class AboutApplet : public SettingsPanel {
public:
  const char* title() const override { return "About  mishmeshUp"; }
  void begin(AppletContext& ctx) override;
  int  renderBody(Canvas& c, int x, int y, int w, int h) override;
  bool onInput(InputEvent ev) override;
  bool modalActive() const override { return false; }

private:
  AppServices* _app = nullptr;
  QrView _qr;
};

AboutApplet& aboutApplet();

}  // namespace mishmesh