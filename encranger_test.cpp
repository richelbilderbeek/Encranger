// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <QApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "encranger.h"
#include "encrangermaindialog.h"
#include "encrangermenudialog.h"
#include "qtencrangermaindialog.h"
#include "qtencrangermenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_encranger()
{
  const std::vector<std::string> texts {
    "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz",
    "a cde ghijklm opqrstuvwxyzabc efghijklmnopqrstuvwxyzabcdefghi klmnopqrstuvwxyz",
    "a",
    " a",
    "a ",
    " a ",
    "  a  "
  };
  for (const std::string& s: texts)
  {
    for (const int key: {1, 2, 4, 1024, 32768})
    {
      const ribi::Encranger e(key);
      check(e.Deencrypt(e.Encrypt(s)) == s, "Deencrypting an encrypted text gives the text back");
      const ribi::Encranger faker(key + 1);
      check(faker.Deencrypt(e.Encrypt(s)) != s, "Deencrypting with another key does not give the text back");
    }
  }
  // Tabs and newlines are encrypted as spaces
  const ribi::Encranger e(42);
  check(e.Deencrypt(e.Encrypt("a\tb\nc")) == "a b c", "Tabs and newlines become spaces");
  check(!ribi::Encranger::GetVersion().empty(), "GetVersion");
  check(!ribi::Encranger::GetVersionHistory().empty(), "GetVersionHistory");
}

void test_main_dialog()
{
  ribi::ToolEncrangerMainDialog d(3);
  check(d.GetKey() == 3, "GetKey");
  d.SetKey(123);
  check(d.GetKey() == 123, "SetKey");
  const std::string s = "Hello World";
  d.SetPlainText(s);
  d.Encrypt();
  const std::string encrypted = d.GetEncryptedText();
  check(encrypted != s, "Encrypt");
  d.SetPlainText("");
  d.SetEncryptedText(encrypted);
  d.Deencrypt();
  check(d.GetPlainText() == s, "Deencrypt");
}

void test_menu_dialog()
{
  ribi::ToolEncrangerMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"Encranger", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"Encranger"} ) == 1, "Without arguments, show the help");
  check(d.Execute( {"Encranger", "-k", "123", "--text", "Hello World", "-s"} ) == 0, "Encrypt silently");
  check(d.Execute( {"Encranger", "-k", "123", "-t", "Hello World"} ) == 0, "Encrypt");
  check(d.Execute( {"Encranger", "--key", "123", "--cipher", "Hello World", "--silence"} ) == 0, "Deencrypt silently");
  check(d.Execute( {"Encranger", "-k", "123", "-c", "Hello World"} ) == 0, "Deencrypt");
  check(d.Execute( {"Encranger", "-k", "one", "-t", "Hello World"} ) == 1, "Invalid key");
  check(d.Execute( {"Encranger", "-k", "123"} ) == 1, "No text");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_main_dialog()
{
  ribi::QtToolEncrangerMainDialog d;
  QLineEdit * const plaintext = d.findChild<QLineEdit*>("edit_plaintext");
  QLineEdit * const encrypted = d.findChild<QLineEdit*>("edit_encrypted_text");
  d.findChild<QSpinBox*>("box_key")->setValue(7);
  plaintext->setText("Hello World");
  d.findChild<QPushButton*>("button_encrypt")->click();
  check(encrypted->text() != "Hello World", "Encrypt");
  plaintext->clear();
  d.findChild<QPushButton*>("button_deencrypt")->click();
  check(plaintext->text() == "Hello World", "Deencrypt");
}

void test_qt_menu_dialog()
{
  ribi::QtToolEncrangerMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_encranger();
  test_main_dialog();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
