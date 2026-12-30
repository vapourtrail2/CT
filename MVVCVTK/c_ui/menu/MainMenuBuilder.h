#pragma once

class QMenuBar;
struct MainWindowActions;

namespace MainMenuBuilder
{
	void build(QMenuBar& menuBar,const MainWindowActions& actions);
}