/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "Update.h"
#include <launch/LaunchTask.h>

void Update::executeTask()
{
    if(m_aborted)
    {
        emitFailed(tr("Task aborted."));
        return;
    }
    m_updateTask.reset(m_parent->instance()->createUpdateTask(m_mode));
    if(m_updateTask)
    {
        connectUpdateTask();
        emit progressReportingRequest();
        return;
    }
    emitSucceeded();
}

void Update::connectUpdateTask()
{
    connect(m_updateTask.get(), SIGNAL(finished()), this, SLOT(updateFinished()));
    connect(m_updateTask.get(), &Task::progress, this, &Task::setProgress);
    connect(m_updateTask.get(), &Task::status, this, &Task::setStatus);
}

void Update::proceed()
{
    m_updateTask->start();
}

void Update::updateFinished()
{
    if(m_updateTask->wasSuccessful())
    {
        m_updateTask.reset();
        emitSucceeded();
    }
    else if(m_fallbackToLocal && m_mode == Net::Mode::Online && !m_triedLocal && !m_aborted)
    {
        // The online update failed (typically: no network). Try to launch with what is already on disk.
        m_triedLocal = true;
        QString failure = m_updateTask->failReason();
        emit logLine(tr("Could not update the game files: %1\n\nFalling back to the files that are already downloaded.\n\n").arg(failure), MessageLevel::Warning);
        m_updateTask.reset(m_parent->instance()->createUpdateTask(Net::Mode::Offline));
        if(!m_updateTask)
        {
            emitSucceeded();
            return;
        }
        connectUpdateTask();
        m_updateTask->start();
    }
    else
    {
        QString reason = tr("Instance update failed because: %1\n\n").arg(m_updateTask->failReason());
        m_updateTask.reset();
        emit logLine(reason, MessageLevel::Fatal);
        emitFailed(reason);
    }
}

bool Update::canAbort() const
{
    if(m_updateTask)
    {
        return m_updateTask->canAbort();
    }
    return true;
}


bool Update::abort()
{
    m_aborted = true;
    if(m_updateTask)
    {
        if(m_updateTask->canAbort())
        {
            return m_updateTask->abort();
        }
    }
    return true;
}
