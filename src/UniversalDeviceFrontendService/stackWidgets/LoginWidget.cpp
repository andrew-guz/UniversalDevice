#include "LoginWidget.hpp"

#include <chrono>
#include <memory>
#include <string>

#include <Wt/Http/Cookie.h>
#include <Wt/WApplication.h>
#include <Wt/WDialog.h>
#include <Wt/WGlobal.h>
#include <Wt/WGridLayout.h>
#include <Wt/WGroupBox.h>
#include <Wt/WPasswordEdit.h>
#include <Wt/WPushButton.h>

#include "AccountManager.hpp"
#include "ApplicationSettings.hpp"
#include "BaseStackWidget.hpp"
#include "Enums.hpp"
#include "IStackHolder.hpp"
#include "SessionStore.hpp"
#include "WidgetHelper.hpp"

using namespace Wt;

LoginWidget::LoginWidget(IStackHolder* stackHolder, const ApplicationSettings& settings) :
    BaseStackWidget(stackHolder, settings) {
    auto mainLayout = setLayout(std::make_unique<WGridLayout>());
    auto box = mainLayout->addWidget(std::make_unique<WGroupBox>(), 0, 0, AlignmentFlag::Center | AlignmentFlag::Top);
    box->setTitle("Вход");
    auto boxLayout = box->setLayout(std::make_unique<WGridLayout>());
    boxLayout->addWidget(std::make_unique<WText>("Логин:"), 0, 0, AlignmentFlag::Left);
    _login = boxLayout->addWidget(std::make_unique<WLineEdit>(), 0, 1);
    _login->enterPressed().connect([this]() { Login(); });
    boxLayout->addWidget(std::make_unique<WText>("Пароль:"), 1, 0, AlignmentFlag::Left);
    _password = boxLayout->addWidget(std::make_unique<WPasswordEdit>(), 1, 1);
    _password->enterPressed().connect([this]() { Login(); });
    auto okBtn = boxLayout->addWidget(std::make_unique<WPushButton>("Вход"), 2, 1, AlignmentFlag::Right);
    okBtn->clicked().connect([this]() { Login(); });
    okBtn->enterPressed().connect([this]() { Login(); });
}

void LoginWidget::Initialize(const std::string& data) {
    _login->setText({});
    _password->setText({});
    if (data.size()) {
        const auto session = SessionStore::Instance()->Find(data);
        if (session.has_value()) {
            _stackHolder->SetSessionId(data);
            _stackHolder->SetAccountType(session->_accountType);
            _stackHolder->SetWidget(StackWidgetType::Devices, {});
        }
    }
}

void LoginWidget::Login() {
    const std::string login = _login->text().toUTF8();
    const std::string password = _password->text().toUTF8();
    const AccountType accountType = AccountManager::Instance()->GetAccountType(login, password);
    if (accountType == AccountType::Undefined) {
        WidgetHelper::ShowSimpleMessage(this, "Ошибка", "Неизвестный пользователь!");
        return;
    }

    if (accountType != AccountType::Viewer && accountType != AccountType::User && accountType != AccountType::Admin) {
        WidgetHelper::ShowSimpleMessage(this, "Ошибка", "У вас недостаточно прав!");
        return;
    }

    _stackHolder->SetAccountType(accountType);
    const std::string sessionId = SessionStore::Instance()->Create(login, accountType);
    _stackHolder->SetSessionId(sessionId);
    Http::Cookie authorizationCookie("authorization");
    authorizationCookie.setMaxAge(std::chrono::seconds(60 * 60 * 24 * 10));
    authorizationCookie.setSecure(true);
    authorizationCookie.setValue(sessionId);
    WApplication::instance()->setCookie(authorizationCookie);
    _stackHolder->SetWidget(StackWidgetType::Devices, {});
}
